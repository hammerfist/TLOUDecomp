// shared/src/gamelib/ndphys/jointed-body.cpp (TU 915).
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "unk/assert.h"
#include "unk/ndphys.h"
#include "unk/process.h"
#include "unk/msg.h"
#include "unk/corelib-memory.h"
#include "unk/gamelib-script.h"
#include "unk/startup.h"
#include "unk/script.h"
#include "unk/ndlib-io.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/mat33.h"

#define JB_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/jointed-body.cpp"

template<class T> static inline T& Field(void* base, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
}
template<class T> static inline const T& Field(const void* base, size_t offset)
{
    return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(base) + offset);
}

struct Unk_915Joint {
    uint32_t id;
    int32_t parent;
    uint8_t pad_08[8];
};
struct Unk_915Mapping {
    int16_t source, target;
    uint8_t pad_04[0x3c];
};
struct Unk_915Chain {
    int16_t sourceStart, sourceEnd, targetStart, targetEnd;
    uint8_t pad_08[0x68];
};
// Joint group record, 8 bytes [V stride 8 at 0x8d08f9]: only the joint count at +0 is read.
// A record rather than a byte array: the count load is hoisted past the u64 mask stores in
// sub_08d0920 [V 0x8d0928], which a char access would forbid.  INFERRED layout.
struct Unk_915JointGroup {
    uint8_t count;
    uint8_t pad_01[7];
};
struct Unk_915Mapper {
    uint8_t pad_00[16];
    Unk_915Mapping* mappings;
    int32_t count;
    uint8_t pad_1c[4];
    Unk_915Chain* chains;
    int32_t chainCount;
};

static inline const Unk_915Joint* JointTable(const uint8_t* skeleton)
{
    const uint8_t* table = skeleton + Field<uint32_t>(skeleton, 0x4c);
    return reinterpret_cast<const Unk_915Joint*>(table + Field<uint32_t>(table, 0x14));
}

// @func 0x008d08e0
void sub_08d08e0(int32_t joint, uint64_t* mask, const Unk_915JointGroup* groups)
{
    while (joint >= groups->count) {
        joint -= groups->count;
        groups++;
        mask += 2;
    }
    mask[uint32_t(joint) >> 6] |= 0x8000000000000000ull >> (joint & 63);
}

// @func 0x008d0920
void sub_08d0920(int32_t joint, uint64_t* mask, const Unk_915Joint* joints, const Unk_915JointGroup* groups)
{
    for (; joint >= 0; joint = joints[joint].parent)
        sub_08d08e0(joint, mask, groups);
}

// @func 0x008d0980
void sub_08d0980(const Unk_JointedBodySkel*, const Unk_915Mapper* map, const uint8_t* skeleton, uint64_t* mask)
{
    const Unk_915JointGroup* groups = (const Unk_915JointGroup*)(skeleton + Field<uint32_t>(skeleton, 0x38));
    const Unk_915Joint* joints = JointTable(skeleton);
    for (int32_t i = 0; i < map->count; ++i)
        sub_08d0920(map->mappings[i].target, mask, joints, groups);
    for (int32_t i = 0; i < map->chainCount; ++i)
        sub_08d0920(map->chains[i].targetEnd, mask, joints, groups);
}

static inline Unk_HkRigidBody** Bodies(const Unk_JointedBodySkel* skel)
{
    return Field<Unk_HkRigidBody**>(skel, 0x10);
}
static inline Unk_HkRigidBody* MappedBody(const Unk_JointedBodySkel* skel, int32_t index)
{
    int32_t i = skel->field_30[index];
    return i < 0 ? NULL : Bodies(skel)[i];
}
static inline bool Dynamic(const Unk_HkRigidBody* body)
{
    return (Field<uint8_t>(body, 0x15c) & 0xfe) != 4;
}

static inline void MarkMapping(int32_t source, int32_t target, const Unk_915Joint* joints,
                               const Unk_915JointGroup* groups, uint64_t* mask, bool parents)
{
    if (parents) {
        int32_t ancestor = target;
        for (int n = 0; n < 2 && ancestor > 0; ++n)
            ancestor = joints[ancestor].parent;
        if (!source || ancestor <= 0) {
            sub_08d0920(target, mask, joints, groups);
            return;
        }
    }
    sub_08d08e0(target, mask, groups);
}

// @func 0x008d0ad0
void sub_08d0ad0(const Unk_JointedBodySkel* skel, const Unk_915Mapper* map, const uint8_t* skeleton, uint64_t* mask, bool parents)
{
    const Unk_915JointGroup* groups = (const Unk_915JointGroup*)(skeleton + Field<uint32_t>(skeleton, 0x38));
    const Unk_915Joint* joints = JointTable(skeleton);
    for (int32_t i = 0; i < map->count; ++i) {
        const Unk_915Mapping& entry = map->mappings[i];
        Unk_HkRigidBody* body = MappedBody(skel, entry.source);
        if (body && Dynamic(body))
            MarkMapping(entry.source, entry.target, joints, groups, mask, parents);
    }
    for (int32_t i = 0; i < map->chainCount; ++i) {
        const Unk_915Chain& chain = map->chains[i];
        Unk_HkRigidBody* end = MappedBody(skel, chain.sourceEnd);
        if (!end)
            continue;
        if (Dynamic(end)) {
            for (int32_t j = chain.targetEnd; j != chain.targetStart; j = joints[uint32_t(j)].parent)
                sub_08d08e0(j, mask, groups);
        }
        Unk_HkRigidBody* start = MappedBody(skel, chain.sourceStart);
        if (start && Dynamic(start))
            MarkMapping(chain.sourceStart, chain.targetStart, joints, groups, mask, parents);
    }
}

static inline bool IsOk3(__m128 v)
{
    return !(_mm_movemask_ps(_mm_cmpunord_ps(_mm_setzero_ps(), v)) & 7);
}

// @func 0x008d0f80
void jbApplyHardKeyFrame(const __m128* pos, const __m128* rot, float invDt, Unk_HkRigidBody* body)
{
    float time = sub_0f77200(g_16982c0.m_pWorld);
    sub_0f69180(body);
    Unk_HkTransform& transform = Field<Unk_HkTransform>(body, 0x170);
    sub_0e20300(transform.m_col, &Field<__m128>(body, 0x1e0));
    __m128 center = Field<__m128>(body, 0x1f0);
    __m128 v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(center[0]), transform.m_col[0]),
                          _mm_mul_ps(_mm_set1_ps(center[1]), transform.m_col[1]));
    v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(center[2]), transform.m_col[2]), v);
    transform.m_translation = _mm_sub_ps(body->field_1c0, v);
    sub_08e9b70(pos, rot, body, time, invDt);
    RECON_ASSERT(IsOk3(Field<__m128>(body, 0x230)), "pRigidMotion->getLinearVelocity().isOk3()",
                 JB_FILE, "jbApplyHardKeyFrame", 0x10c);
    RECON_ASSERT(IsOk3(Field<__m128>(body, 0x240)), "pRigidMotion->getAngularVelocity().isOk3()",
                 JB_FILE, "jbApplyHardKeyFrame", 0x10d);
}

static inline float LengthSquared(__m128 v)
{
    return _mm_cvtss_f32(_mm_dp_ps(v, v, 0x7f));
}

// @func 0x008d10d0
void CopyToRagdollKeyframedOnly(const Unk_HkQsTransform* pose, const Unk_JointedBodySkel* skel)
{
    for (int32_t i = 0; i < skel->field_40->m_count; ++i) {
        Unk_HkRigidBody* body = MappedBody(skel, i);
        if (!body || Field<uint8_t>(body, 0x15c) != 4)
            continue;
        Unk_HkQsTransform wsBone = pose[i];
        RECON_ASSERT(sub_0e214a0(&wsBone), "wsBone.isOk()", JB_FILE, "CopyToRagdollKeyframedOnly", 0x125);
        if (LengthSquared(_mm_sub_ps(wsBone.m_translation, body->field_1a0)) > 1e-6f ||
            fabsf(_mm_cvtss_f32(_mm_dp_ps(Field<__m128>(body, 0x1e0), wsBone.m_rotation, 0xff))) < 0.9999f ||
            LengthSquared(Field<__m128>(body, 0x230)) > 0.0001f ||
            LengthSquared(Field<__m128>(body, 0x240)) > 0.0001f)
            jbApplyHardKeyFrame(&wsBone.m_translation, &wsBone.m_rotation, Field<float>(&g_16982c0, 0x59c), body);
    }
}

// @func 0x008d1380
uint32_t sub_08d1380(void* resource)
{
    uint32_t count = 0;
    // Q14: fetch the first instance before counting, then look up its successor after each increment.
    void* previous = sub_0ffa970(resource, "RagdollInstance", NULL);
    if (!previous)
        return 0;
    do {
        ++count;
        previous = sub_0ffa970(resource, "RagdollInstance", previous);
    } while (previous);
    return count;
}

// @func 0x008d13e0
uint32_t sub_08d13e0(const Unk_JointedBodySkel* skel)
{
    uint32_t other = 0, keyframed = 0;
    for (uint32_t i = 0; i < skel->m_numBodies; ++i) {
        if (Field<uint8_t>(Bodies(skel)[int32_t(i)], 0x15c) == 4)   // int index (movsxd)
            ++keyframed;
        else
            ++other;
    }
    if (!other)
        return 1;
    if (!keyframed)
        return 2;
    return 3;
}

// @func 0x008d1440
const char* sub_08d1440(Process* owner)
{
    static char name[31]; // 0x1698100
    if (!owner)
        return "???";
    memset(name, 0, sizeof(name));
    snprintf(name, sizeof(name), "%s", owner->vf_30());
    name[30] = 0;
    if (name[29])
        name[28] = name[29] = '.';
    return name;
}

// @func 0x008d14c0
const char* sub_08d14c0(Unk_ProcessHandle handle)
{
    return sub_08d1440(Unk_ProcessFromHandle(handle.m_pRec, handle.m_id));
}

struct Unk_915Path {
    int16_t* data;
    int32_t count;
    uint32_t capacity;
    void Prepend(int16_t joint)
    {
        int32_t size = count + 1;
        int32_t available = capacity & 0x3fffffff;
        if (size > available)
            sub_0e1bfd0(&g_1c06680, this, size > 2 * available ? size : 2 * available, 2);
        sub_0e267d0(data + 1, data, count * 2);
        data[0] = joint;
        count = size;
    }
};

// @func 0x008d15a0
bool sub_08d15a0(const Unk_915Joint* joints, int16_t first, int16_t last, Unk_915Path* path)
{
    while (last > 0 && last != first) {
        path->Prepend(last);
        last = joints[last].parent;
    }
    path->Prepend(first);
    return last >= 0;
}

static inline Locator ConstraintLocator(void* data, uint32_t index)
{
    Unk_HkTransform xf;
    sub_0f645c0(data, index, &xf);
    __m128 rotation;
    sub_0e22970(&rotation, &xf);
    return Locator(xf.m_translation, rotation);
}

// @func 0x008d16e0
Locator sub_08d16e0(void* data)
{
    return ConstraintLocator(data, 0);
}

// @func 0x008d1740
Locator sub_08d1740(void* data)
{
    return ConstraintLocator(data, 1);
}

// @func 0x008d17a0
void sub_08d17a0(void* data, const Locator& loc)
{
    Unk_HkTransform xf;
    __m128 rotation = loc.m_rot.m;
    sub_0e20300(xf.m_col, &rotation);
    xf.m_translation = loc.m_pos.m;
    sub_0f644e0(data, &xf, 1);
}

static inline void** Constraints(const Unk_JointedBodySkel* skel)
{
    return Field<void**>(skel, 0x20);
}

// @func 0x008d1820
bool sub_08d1820(const Unk_JointedBodySkel* skel, int32_t i)
{
    void* constraint = Constraints(skel)[i];
    if (constraint && !Field<void*>(constraint, 0x30))
        return true;
    return false;
}

// @func 0x008d1840
bool sub_08d1840(const Unk_JointedBodySkel* skel)
{
    for (uint32_t i = 0; i < Field<uint32_t>(skel, 0x28); ++i)
        if (sub_08d1820(skel, i))
            return true;
    return false;
}

// @func 0x008d1ef0
void sub_08d1ef0(const Unk_JointedBodySkel* skel, uint32_t layer)
{
    for (uint32_t i = 0; i < skel->m_numBodies; ++i)
        sub_08e9800(Bodies(skel)[(int32_t)i], layer, false);   // Q14: signed index (movsxd each pass)
}


static inline void* AllocatePose(int32_t bytes)
{
    if (!bytes)
        return NULL;
    Unk_HkMemoryRouter* router = tls_m018;
    uint8_t*& cursor = Field<uint8_t*>(router, 0x18);
    if (bytes > Field<int32_t>(router, 0x10) || cursor + bytes > Field<uint8_t*>(router, 0x20))
        return sub_0e25270(router, bytes);
    void* start = cursor;
    cursor += bytes;
    return start;
}

static inline void ReleasePose(void* ptr, int32_t bytes)
{
    Unk_HkMemoryRouter* router = tls_m018;
    void*& cursor = Field<void*>(router, 0x18);
    if (bytes <= Field<int32_t>(router, 0x10) && uintptr_t(ptr) + bytes == uintptr_t(cursor) &&
        Field<void*>(router, 0x28) != ptr)
        cursor = ptr;
    else
        sub_0e25650(router, ptr, bytes);
}

static inline int32_t FindJoint(const Unk_JointedBodySkel* skel, const Unk_HkRigidBody* body)
{
    for (int32_t i = 0; i < int32_t(skel->m_numBodies); ++i) {
        if (Bodies(skel)[i] == body) {
            for (int32_t j = 0; j < Field<int32_t>(skel, 0x38); ++j)
                if (skel->field_30[j] == i)
                    return j;
            break;
        }
    }
    return -1;
}

static inline Locator Compose(const Locator& a, const Locator& b)
{
    return Locator(_mm_add_ps(a.m_pos.m, UnkQ_Rotate(a.m_rot.m, b.m_pos.m)), UnkQ_Mul(a.m_rot.m, b.m_rot.m));
}

// @func 0x008d1880
void sub_08d1880(const Unk_JointedBodySkel* skel, const Unk_HkQsTransform* pose, NdLocatableObject* owner)
{
    if (!sub_08d1840(skel))
        return;
    Locator world = owner->m_boundFrame.GetLocatorWs();
    int32_t count = skel->field_40->m_count;
    int32_t bytes = (count * 0x30 + 127) & ~127;
    Unk_HkQsTransform* reference = static_cast<Unk_HkQsTransform*>(AllocatePose(bytes));
    sub_0e12640(count, Field<int16_t*>(skel->field_40, 0x18),
                Field<Unk_HkQsTransform*>(skel->field_40, 0x38), reference);
    for (uint32_t i = 0; i < Field<uint32_t>(skel, 0x28); ++i) {
        if (!sub_08d1820(skel, i))
            continue;
        void* constraint = Constraints(skel)[i];
        void* data = Field<void*>(constraint, 0x18);
        if (!sub_0f641b0(data))
            continue;
        // The image assumes the constraint's first body has a joint.
        int32_t j = FindJoint(skel, Field<Unk_HkRigidBody*>(constraint, 0x28));
        __m128 pos = UnkQ_InvRotate(world.m_rot.m, _mm_sub_ps(pose[j].m_translation, world.m_pos.m));
        __m128 rot = UnkQ_Mul(UnkQ_Conj(world.m_rot.m), pose[j].m_rotation);
        Locator delta(_mm_sub_ps(pos, reference[j].m_translation), UnkQ_Mul(rot, UnkQ_Conj(reference[j].m_rotation)));
        Locator loc = Compose(world, Compose(delta, sub_08d1740(data)));
        sub_08d17a0(data, loc);
        RigidBody* parent = owner->sub_07cdf20();
        if (parent) {
            if (Unk_HkRigidBody* entity = Field<Unk_HkRigidBody*>(parent, 0x40)) {
                __m128 pivot;
                sub_0e24a20(&pivot, &Field<__m128>(entity, 0x170), &loc.m_pos.m);
                sub_0f64420(data, &pivot, 1);
                Constraints(skel)[i] = sub_0f5e410(constraint, Field<Unk_HkRigidBody*>(constraint, 0x28), entity, 0);
                static_cast<Unk_HkReferencedObject*>(constraint)->sub_0e26d90();
            }
        }
    }
    ReleasePose(reference, bytes);
}

// @func 0x008d1f40
void SetMotionTypePhysical(const Unk_JointedBodySkel* skel, int32_t quality, int32_t priority)
{
    for (uint32_t i = 0; i < uint32_t(skel->field_40->m_count); ++i) {
        Unk_HkRigidBody* body = MappedBody(skel, i);
        if (!body)
            continue;
        if (Field<uint8_t>(body, 0x15c) == 4)
            sub_0f6acc0(body, 1, 1, 0);
        // Q14: motion type 4 or 5 tested as (type | 1) == 5, the form the original compares
        RECON_ASSERT(uint8_t(Field<uint8_t>(body, 0x15c) | 1) != 5,
                     "!pBody->isFixedOrKeyframed()", JB_FILE, "SetMotionTypePhysical", 0x22f);
        int8_t& value = Field<int8_t>(body, 0x4a);
        if (value >= 2 && value < quality)
            value = quality;
    }
    for (uint32_t i = 0; i < Field<uint32_t>(skel, 0x28); ++i) {
        void* constraint = Constraints(skel)[int32_t(i)];   // int index (movsxd)
        if (constraint && Field<uint8_t>(constraint, 0x38) && Field<uint8_t>(constraint, 0x38) < priority)
            sub_0f5e390(constraint, priority);
    }
}

// @func 0x008d2070
void sub_08d2070()
{
}

// @func 0x008d2080
void sub_08d2080(void* body)
{
    Field<void**>(body, 0) = vt_14e72f0 + 2;
    Field<Unk_ProcessHandleRec*>(body, 0x30) = NULL;
    Field<uint32_t>(body, 0x38) = 0;
    memset(&Field<uint8_t>(body, 8), 0, 0x20);
    memset(&Field<uint8_t>(body, 0x40), 0, 0x18);
    Field<int32_t>(body, 0x7c) = -1;
    Field<int32_t>(body, 0x80) = 0;
}

static inline const Unk_JointedBodySkel* Prototype(const void* body)
{
    return Field<const Unk_JointedBodySkel*>(body, 8);
}
static inline Unk_JointedBodySkel*& Ragdoll(void* body)
{
    return Field<Unk_JointedBodySkel*>(body, 0x50);
}
static inline RigidBody*& Handles(void* body)
{
    return Field<RigidBody*>(body, 0x58);
}
static inline uint8_t* Probe(const RigidBody& handle)
{
    return Field<uint8_t*>(g_16cdb20, 0) + handle.m_handleIndex * 0x60;
}
static inline NdGameObject* Owner(void* body)
{
    const Unk_ProcessHandle& h = Field<Unk_ProcessHandle>(body, 0x30);
    return static_cast<NdGameObject*>(Unk_ProcessFromHandle(h.m_pRec, h.m_id));
}

// @func 0x008d26c0
uint32_t sub_08d26c0(const void* body)
{
    return Field<const Unk_JointedBodySkelB*>(body, 0x10)->m_count;
}

static inline void InitHandle(RigidBody& body, Unk_HkRigidBody* entity)
{
    typedef void* (*GetMotion)(Unk_HkRigidBody*);
    void* motion = Field<GetMotion>(Field<void*>(entity, 0), 0x30)(entity);
    __m128 v = Field<__m128>(motion, 0x80);
    __m128 d = _mm_dp_ps(v, v, 0x7f);
    __m128 r = _mm_rsqrt_ps(d);
    __m128 t = _mm_sub_ps(_mm_set1_ps(3), _mm_mul_ps(r, _mm_mul_ps(d, r)));
    __m128 length = _mm_mul_ps(d, _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), t));
    float radius = _mm_cvtss_f32(_mm_andnot_ps(_mm_cmple_ps(d, _mm_setzero_ps()), length)) +
                   Field<float>(motion, 0xa0);
    body.m_loc = body.m_locPrev = Locator(_mm_set_ps(radius, 0, 0, 0), _mm_set_ps(1, 0, 0, 0));
    memset(body.pad_40, 0, sizeof(body.pad_40));
    body.m_handleId = 0;
    body.m_handleIndex = 0;
    Field<uint8_t>(&body, 0x56) &= 0xfe;
    Field<uint8_t>(&body, 0x57) = 0;
}

// @func 0x008d26d0
void sub_08d26d0(void* body)
{
    int32_t count = Prototype(body)->m_numBodies;
    Handles(body) = new RigidBody[count];
    for (int32_t i = 0; i < count; ++i)
        InitHandle(Handles(body)[i], Bodies(Prototype(body))[i]);
    AllocateHandles(Handles(body), count);
    void* storage = new uint8_t[size_t(count) * 0x20];
    Field<void*>(body, 0x28) = storage;
    memset(storage, 0, size_t(count) * 0x20);
}

// @func 0x008d2850
uint32_t sub_08d2850(void* body)
{
    return Prototype(body)->m_numBodies;
}

// @func 0x008d2860
void sub_08d2860(void* body)
{
    int32_t count = sub_08d2850(body);
    for (int32_t i = 0; i < count; ++i) {
        uint16_t index = Handles(body)[i].m_handleIndex;
        g_16cdb28[index >> 6] |= uint64_t(1) << (index & 63);
    }
}

// @func 0x008d28a0
void sub_08d28a0(void* body)
{
    int32_t count = sub_08d2850(body);
    for (int32_t i = 0; i < count; ++i) {
        uint16_t index = Handles(body)[i].m_handleIndex;
        g_16cdb28[index >> 6] &= ~(uint64_t(1) << (index & 63));
    }
}

// @func 0x008d28e0
void sub_08d28e0(Unk_14e87b8* body, uint64_t* mask)
{
    void* anim = sub_07dea90(Owner(body));
    void* info = Field<void*>(anim, 0x98);
    if (!info)
        info = Field<void*>(anim, 0x18);
    const uint8_t* skeleton = Field<uint8_t*>(info, 0x28);
    const Unk_JointedBodySkel* skel = Ragdoll(body) ? Ragdoll(body) : Prototype(body);
    bool parents = body->vf_28() != NULL;
    const Unk_915Mapper* mapper = Field<Unk_915Mapper*>(body, 0x20);
    switch (Field<int32_t>(body, 0x7c)) {
    case 3:
    case 7:
        if (!Field<uint8_t>(body, 0xb9)) {
            sub_08d0980(skel, mapper, skeleton, mask);
            break;
        }
        // fall through
    case 2:
    case 6:
        sub_08d0ad0(skel, mapper, skeleton, mask, parents);
        break;
    }
}

// @func 0x008d2a10
void sub_08d2a10(Unk_14e87b8* body)
{
    sub_08e3df0();
    uint32_t count = sub_08d2850(body);
    for (uint32_t i = 0; i < count; ++i) {
        RigidBody& handle = Handles(body)[i];
        if (Unk_PhysFx* fx = Field<Unk_PhysFx*>(&handle, 0x48))
            sub_0930d10(fx, NULL);
        if (handle.m_handleId) {
            Field<void*>(Probe(handle), 0x48) = NULL;
            Field<void*>(Probe(handle), 0x40) = NULL;
            FreeHandle(handle);
        }
    }
    if (Ragdoll(body))
        body->vf_98();
    sub_08e40f0();
    uint32_t refs = Field<uint32_t>(Prototype(body), 8);
    if ((refs & 0x7fff) && (refs >> 16) == 1) {
        for (size_t offset = 0x18; offset <= 0x20; offset += 8) {
            if (void* mapper = Field<void*>(body, offset)) {
                sub_0e10f60(mapper);
                tls_m018->m_pHeap->BlockFree(mapper, 0x80);
            }
        }
    }
    reinterpret_cast<Unk_HkReferencedObject*>(const_cast<Unk_JointedBodySkel*>(body->m_pSkel))->sub_0e26d90();
}


static inline Unk_HkQsTransform*& Pose(void* body, size_t offset = 0x40)
{
    return Field<Unk_HkQsTransform*>(body, offset);
}

// @func 0x008d20d0
void Init(void* body, NdGameObject* owner, Unk_JointedBodySkel* skel, void* forward, void* reverse, uint32_t compositeBodyIndex, float f0, float f1, uint8_t jointedBodyIndex, uint32_t a7, void* a8, bool, bool, void* a11, bool a12, bool a13)
{
    Unk_ProcessHandle& h = Field<Unk_ProcessHandle>(body, 0x30);
    h.m_pRec = owner ? owner->m_pHandle : NULL;
    h.m_id = owner ? owner->field_8c : 0;
    Field<Unk_JointedBodySkel*>(body, 8) = skel;
    Field<const Unk_JointedBodySkelB*>(body, 0x10) = skel->field_40;
    Field<void*>(body, 0x18) = forward;
    Field<void*>(body, 0x20) = reverse;
    Field<uint32_t>(body, 0x84) = 9;
    Field<uint32_t>(body, 0x68) = a7;
    Handles(body) = NULL;
    Field<void*>(body, 0x28) = NULL;
    Field<void*>(body, 0x60) = a8;
    memset(&Field<uint8_t>(body, 0xa9), 0, 0x12);
    Field<uint8_t>(body, 0xae) = a12;
    Field<float>(body, 0x88) = f0;
    Field<uint8_t>(body, 0xb1) = 1;
    Field<uint8_t>(body, 0xb4) = 1;
    Field<uint8_t>(body, 0xb5) = 1;
    Field<float>(body, 0x8c) = 1.0f;
    Field<float>(body, 0xa0) = f1 >= 0 ? f1 : g_15208b4;
    Field<uint64_t>(body, 0x70) = 0;
    Field<uint8_t>(body, 0xb8) = 1;
    Field<uint8_t>(body, 0xb9) = 1;
    Field<uint32_t>(body, 0x78) = 0;
    sub_0e26c80(skel);
    Field<uint32_t>(body, 0xa4) = compositeBodyIndex;
    Field<uint8_t>(body, 0xa8) = jointedBodyIndex;
    Field<void*>(body, 0x90) = a11;
    RECON_ASSERTF(compositeBodyIndex < 1024, "compositeBodyIndex < 1024", JB_FILE, "Init", 0x2bd,
                  "More than 1024 CompositeBodies with JointedBodies in the world!");
    RECON_ASSERTF(jointedBodyIndex < 64, "jointedBodyIndex < 64", JB_FILE, "Init", 0x2be,
                  "More than 64 JointedBodies on a single CompositeBody!");
    RECON_ASSERTF(int32_t(skel->m_numBodies) < 256, "pRagdoll->m_rigidBodies.getSize() < 256", JB_FILE, "Init", 0x2bf,
                  "More than 256 joints on a single JointedBody!");
    uint32_t count = sub_08d26c0(body);
    Pose(body) = new Unk_HkQsTransform[2 * count];
    Pose(body, 0x48) = Pose(body) + count;
    void* anim = sub_07dea90(owner);
    auto cache = static_cast<Unk_AnimDataSub28*>(sub_09f88d0(sub_07dcc00(owner)));
    if (!Field<void*>(anim, 0x98)) {
        owner->m_boundFrame.GetLocatorWs();
        sub_09f6a80(cache, 0u);
        ScopedTempAllocator temp("", 0, "");
    }
    count = sub_08d26c0(body);
    for (uint32_t i = 0; i < count; ++i) {
        Pose(body)[i].m_translation = _mm_setzero_ps();
        Pose(body)[i].m_rotation = g_1c06690[0x1d];
        Pose(body)[i].m_scale = g_1c06690[2];
    }
    memcpy(Pose(body, 0x48), Pose(body), size_t(count) * sizeof(Unk_HkQsTransform));
    Field<uint32_t>(body, 0x7c) = 0;
    Field<uint32_t>(body, 0x80) = sub_08d13e0(skel);
    Field<__m128*>(body, 0x98) = a13 ? new __m128[sub_08d26c0(body)]() : NULL;
    sub_08d26d0(body);
}

static inline void SetBodyNames(void* body)
{
    Unk_JointedBodySkel* skel = Ragdoll(body);
    uint32_t id = 2 | ((Field<uint32_t>(body, 0xa4) & 0x3ff) << 2) |
                  ((Field<uint8_t>(body, 0xa8) & 0x3f) << 12) | (uint32_t(Field<uint8_t>(body, 0xb8)) << 26);
    const char* name = sub_08d14c0(Field<Unk_ProcessHandle>(body, 0x30));
    for (uint32_t i = 0; i < skel->m_numBodies; ++i) {
        // The 8-bit field at bit 18 is replaced in the running id each pass (and 0xfc03ffff, or).
        id = ((i & 0xff) << 18) | (id & ~(0xffu << 18));
        Unk_HkRigidBody* entity = Bodies(skel)[int32_t(i)];   // int index (movsxd)
        Field<uint64_t>(entity, 0x18) = id;
        sub_0e1ddf0(&Field<uint8_t>(entity, 0xb0), name);
    }
}

// @func 0x008d2b50
void TakeOver(void* body, void* other)
{
    RECON_ASSERT(Prototype(body) == Prototype(other), "m_pRagdollProto == pOtherBody->m_pRagdollProto",
                 JB_FILE, "TakeOver", 0x38e);
    RECON_ASSERT(!Ragdoll(body), "!m_pRagdoll", JB_FILE, "TakeOver", 0x38f);
    Ragdoll(body) = Ragdoll(other);
    Field<uint32_t>(body, 0x7c) = Field<uint32_t>(other, 0x7c);
    Ragdoll(other) = NULL;
    Field<uint32_t>(other, 0x7c) = 0;
    Field<float>(body, 0x88) = Field<float>(other, 0x88);
    Field<uint8_t>(body, 0xb8) = Field<uint8_t>(other, 0xb8);
    Field<uint64_t>(body, 0x70) = Field<uint64_t>(other, 0x70);
    memcpy(Pose(body), Pose(other), size_t(sub_08d26c0(body)) * sizeof(Unk_HkQsTransform));
    memcpy(Pose(body, 0x48), Pose(other, 0x48), size_t(sub_08d26c0(body)) * sizeof(Unk_HkQsTransform));
    sub_08e3df0();
    SetBodyNames(body);
    sub_08d2860(body);
    for (uint32_t i = 0; i < sub_08d2850(body); ++i) {
        Unk_HkRigidBody* entity = Bodies(Ragdoll(body))[i];
        uint32_t group = sub_07e53d0(Owner(body));
        uint32_t& filter = Field<uint32_t>(entity, 0x4c);
        filter = (filter & 0xfffff) | (group << 20);
        uint8_t* info = Probe(Handles(body)[i]);
        memcpy(info, &Handles(other)[i], 0x40);
        Field<uint32_t>(info, 0x54) = filter;
    }
    sub_08e40f0();
}

static inline Locator EntityLocator(const Unk_HkRigidBody* entity)
{
    __m128 pos = entity->field_1a0;
    __m128 rot = Field<__m128>(entity, 0x1e0);
    sub_08e2420(&pos, &rot);
    return Locator(pos, rot);
}

// @func 0x008d2e90
Locator sub_08d2e90(const void* body, uint32_t index)
{
    const Unk_JointedBodySkel* skel = Field<const Unk_JointedBodySkel*>(body, 0x50);
    if (skel)
        if (Unk_HkRigidBody* entity = MappedBody(skel, index))
            return EntityLocator(entity);
    return Locator(_mm_setzero_ps(), _mm_set_ps(1, 0, 0, 0));
}

// @func 0x008d2f20
void sub_08d2f20(void* body, const Locator* locators, uint32_t count)
{
    const uint32_t n = sub_08d2850(body) > count ? count : sub_08d2850(body);
    for (uint32_t i = 0; i < n; ++i) {
        Pose(body)[i].m_translation = locators[i].m_pos.m;
        Pose(body)[i].m_rotation = locators[i].m_rot.m;
    }
    memcpy(Pose(body, 0x48), Pose(body), size_t(sub_08d26c0(body)) * sizeof(Unk_HkQsTransform));
    Field<uint8_t>(body, 0xba) = 1;
}

// @func 0x008d2fa0
void sub_08d2fa0(void* body)
{
    if (!Ragdoll(body))
        return;
    uint32_t count = sub_08d2850(body);
    for (uint32_t i = 0; i < count; ++i) {
        Unk_HkRigidBody* entity = Bodies(Ragdoll(body))[i];
        RigidBody& handle = Handles(body)[i];
        Field<Unk_HkRigidBody*>(&handle, 0x40) = entity;
        handle.m_locPrev = handle.m_loc;
        uint8_t* info = Probe(handle);
        Field<Unk_HkRigidBody*>(info, 0x48) = entity;
        Field<uint16_t>(info, 0x52) = handle.m_handleId;
        Field<void*>(info, 0x40) = Field<void*>(entity, 0x20);
        Field<uint32_t>(info, 0x54) = Field<uint32_t>(entity, 0x4c);
        Locator loc = EntityLocator(entity);
        handle.m_loc.m_pos.m = _mm_blend_ps(loc.m_pos.m, handle.m_loc.m_pos.m, 8);
        handle.m_loc.m_rot = loc.m_rot;
    }
}

static inline __m128 Cross(__m128 a, __m128 b)
{
    __m128 v = _mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(b, _mm_permute_ps(a, 9)));
    return _mm_permute_ps(v, 9);
}

// @func 0x008d30c0
bool sub_08d30c0(const Unk_RsxSkel* skeleton, Unk_Mat44* out, uint32_t joint)
{
    const __m128* packed = static_cast<const __m128*>(sub_09bb0c0(skeleton)) + 3 * (uint64_t)joint;
    __m128 a = packed[0], b = packed[1], c = packed[2], t = _mm_set_ps(1, 0, 0, 0);
    _MM_TRANSPOSE4_PS(a, b, c, t);
    __m128 z = Cross(a, b), x = Cross(b, c), y = Cross(c, a);
    __m128 inv = UnkV_RecipNR(UnkV_Dot3(c, z));
    __m128 zero = _mm_setzero_ps();
    __m128 xy0 = _mm_unpacklo_ps(x, y), xy1 = _mm_unpackhi_ps(x, y);
    x = _mm_shuffle_ps(xy0, z, 4);
    y = _mm_shuffle_ps(xy0, z, 0x1e);
    z = _mm_shuffle_ps(xy1, z, 0x24);
    t = _mm_sub_ps(zero, t);
    __m128 pos = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(t[0]), x), _mm_mul_ps(_mm_set1_ps(t[1]), y));
    pos = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(t[2]), z), pos);
    inv = _mm_blend_ps(inv, zero, 8);
    out->row[0] = _mm_mul_ps(x, inv);
    out->row[1] = _mm_mul_ps(y, inv);
    out->row[2] = _mm_mul_ps(z, inv);
    out->row[3] = _mm_add_ps(_mm_mul_ps(pos, inv), _mm_set_ps(1, 0, 0, 0));
    return true;
}


static inline uint32_t& MotionType(void* body)
{
    return Field<uint32_t>(body, 0x7c);
}

// @func 0x008d49d0
void SetPhysicsDriven(void* body)
{
    RECON_ASSERT(Ragdoll(body), "m_pRagdoll", JB_FILE, "SetPhysicsDriven", 0x664);
    sub_08e3df0();
    for (uint32_t i = 0; i < sub_08d2850(body); ++i) {
        Unk_HkRigidBody* entity = *(Bodies(Ragdoll(body)) + (int32_t)i);   // Q14: signed index (movsxd); pointer-add form for the original base/index registers
        if (Field<uint8_t>(entity, 0x15c) == 4)
            sub_0f6acc0(entity, 1, 1, 0);
        // Tested here as (type | 1) != 5 [V 0x8d4a77].
        RECON_ASSERT((uint8_t)(Field<uint8_t>(entity, 0x15c) | 1) != 5, "!pBody->isFixedOrKeyframed()", JB_FILE,
                     "SetPhysicsDriven", 0x66f);
    }
    sub_08e40f0();
    MotionType(body) = 3;
}

// @func 0x008d4ae0
void SetGameDriven(void* body)
{
    RECON_ASSERT(MotionType(body) == 3, "m_motionType == kRigidBodyMotionTypePhysicsDriven",
                 JB_FILE, "SetGameDriven", 0x64e);
    if (Field<uint32_t>(body, 0x80) == 2)
        return;
    sub_08e3df0();
    for (uint32_t i = 0; i < sub_08d2850(body); ++i) {
        uint8_t motion = Field<uint8_t>(Bodies(Prototype(body))[int32_t(i)], 0x15c);   // int index (movsxd)
        sub_0f6acc0(Bodies(Ragdoll(body))[int32_t(i)], motion, 1, 0);
    }
    sub_08e40f0();
    MotionType(body) = 2;
}

// @func 0x008d4830
bool sub_08d4830(void* body, uint32_t type)
{
    uint32_t& current = MotionType(body);
    if (current == type)
        return true;
    switch (current) {
    case 0:
        if (type != 2 && type != 3)
            return false;
        current = type + 4;
        break;
    case 2:
        if (type == 3) {
            SetPhysicsDriven(body);
        } else if (!type) {
            sub_08e3df0();
            static_cast<Unk_14e87b8*>(body)->vf_98();
            sub_08e40f0();
            current = 0;
        } else
            return false;
        break;
    case 3:
        if (type == 2) {
            SetGameDriven(body);
        } else if (!type) {
            sub_08e3df0();
            static_cast<Unk_14e87b8*>(body)->vf_98();
            current = 0;
            sub_08e40f0();
        } else
            return false;
        break;
    case 6:
    case 7:
        if (type == 9 - current)
            current = type + 4;
        else if (!type)
            current = 0;
        else
            return false;
        break;
    default:
        RECON_ASSERTF(false, "0", JB_FILE, "SetMotionType", 0x644, "JointedBody has unknown MotionType %d", current);
    }
    return true;
}

// @func 0x008d4b90
void sub_08d4b90(void* body, uint32_t layer)
{
    if (Field<uint32_t>(body, 0x84) != layer) {
        Field<uint8_t>(body, 0xaf) = 1;
        Field<uint32_t>(body, 0x84) = layer;
    }
}

// @func 0x008d4bb0
void* sub_08d4bb0(void* body, int32_t i)
{
    if (i >= sub_08d2850(body) || !Ragdoll(body))
        return NULL;
    return Bodies(Ragdoll(body))[i];
}

// @func 0x008d4be0
void* sub_08d4be0(void* body, int32_t i)
{
    return sub_08d4bb0(body, i);
}

// @func 0x008d4c10
Unk_HkRigidBody* sub_08d4c10(void* body, uint32_t i)
{
    const Unk_JointedBodySkel* prototype = Prototype(body);
    return prototype && i < prototype->m_numBodies ? Bodies(prototype)[i] : NULL;
}

static inline uint32_t UserBodyIndex(void* body, const Unk_HkRigidBody* entity, const char* func, uint32_t line)
{
    uint32_t data = Field<uint32_t>(entity, 0x18);
    RECON_ASSERT((data & 3) == 2, "data.m_type == RigidBodyUserData::kTypeJointedBody", JB_FILE, func, line);
    RECON_ASSERT(((data >> 2) & 0x3ff) == Field<uint32_t>(body, 0xa4),
                 "data.m_compositeIndex == m_compositeBodyIndex", JB_FILE, func, line + 1);
    RECON_ASSERT(((data >> 12) & 0x3f) == Field<uint8_t>(body, 0xa8),
                 "data.m_jointedIndex == m_jointedBodyIndex", JB_FILE, func, line + 2);
    return (data >> 18) & 0xff;
}

// @func 0x008d4c30
uint32_t GetBodyIndex(void* body, const Unk_HkRigidBody* entity)
{
    RECON_ASSERT(entity, "pHkBody", JB_FILE, "GetBodyIndex", 0x69a);
    return UserBodyIndex(body, entity, "GetBodyIndex", 0x69f);
}

// @func 0x008d4d60
Locator GetBodyLocator(void* body, int32_t i)
{
    RECON_ASSERT(Ragdoll(body), "m_pRagdoll", JB_FILE, "GetBodyLocator", 0x6b3);
    return EntityLocator(Bodies(Ragdoll(body))[i]);
}

// @func 0x008d4e10
void sub_08d4e10(void* body, Unk_HkAabb* bounds)
{
    bounds->m_min = g_1c06690[0x1e];
    bounds->m_max = _mm_xor_ps(bounds->m_min, _mm_set1_ps(-0.0f));
    uint32_t count = sub_08d2850(body);
    sub_08e4320();
    for (uint32_t i = 0; i < count; ++i) {
        void* entity = sub_08d4bb0(body, i);
        if (!entity)
            continue;
        void* broadPhase = Field<void*>(g_16982c0.m_pWorld, 0x88);
        typedef void (*GetBounds)(void*, const void*, Unk_HkAabb*);
        Unk_HkAabb box;
        Field<GetBounds>(Field<void*>(broadPhase, 0), 0x88)(broadPhase, &Field<uint32_t>(entity, 0x44), &box);
        bounds->m_min = _mm_min_ps(bounds->m_min, box.m_min);
        bounds->m_max = _mm_max_ps(bounds->m_max, box.m_max);
    }
    sub_08e43c0();
}

static inline __m128 Length3(__m128 v)
{
    __m128 d = UnkV_Dot3(v, v);
    return _mm_and_ps(_mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), d), _mm_mul_ps(d, UnkV_RsqrtNR(d)));
}

// @func 0x008d4f00
void sub_08d4f00(void* body, Unk_Vec4* sphere)
{
    Unk_HkAabb box;
    sub_08d4e10(body, &box);
    __m128 extent = _mm_mul_ps(_mm_sub_ps(box.m_max, box.m_min), _mm_set1_ps(0.5f));
    __m128 center = _mm_add_ps(box.m_min, extent);
    sub_08e22c0(&center);
    sphere->m = _mm_blend_ps(center, Length3(extent), 8);
}

struct Unk_915Impulse {
    __m128 linear;
    __m128 angular;
};

static inline Unk_915Impulse& Impulse(void* body, uint32_t i)
{
    return Field<Unk_915Impulse*>(body, 0x28)[i];
}

// @func 0x008d5100
void sub_08d5100(Unk_ContactListener* body, Unk_HkRigidBody* entity, const Unk_Vec4* point, const Unk_Vec4* impulse)
{
    uint32_t i = UserBodyIndex(body, entity, "ApplyImpulse", 0x6ee);
    RECON_ASSERT(i < sub_08d2850(body), "data.m_bodyIndex < GetNumBodies()", JB_FILE, "ApplyImpulse", 0x6f1);
    Unk_915Impulse& out = Impulse(body, i);
    out.linear = _mm_add_ps(out.linear, impulse->m);
    __m128 center = entity->field_1c0;
    sub_08e22c0(&center);
    out.angular = _mm_add_ps(out.angular, Cross(_mm_sub_ps(point->m, center), impulse->m));
}

// @func 0x008d5320
void sub_08d5320(void* body, const Unk_Vec4* origin, const Unk_Vec4* strength, const Unk_Vec4* radius, bool falloff)
{
    uint32_t count = Ragdoll(body)->m_numBodies;
    for (uint32_t i = 0; i < count; ++i) {
        Unk_HkRigidBody* entity = Bodies(Ragdoll(body))[i];
        Unk_Vec4 center = *origin, closest;
        if (!sub_0929630(entity, &center, &closest, radius->m[0]))
            break;
        __m128 delta = _mm_sub_ps(closest.m, origin->m);
        __m128 distance = Length3(delta);
        __m128 amount = strength->m;
        if (falloff)
            amount = _mm_mul_ps(_mm_max_ps(_mm_setzero_ps(), _mm_sub_ps(radius->m, distance)), amount);
        float limit = sub_0f6d530(&Field<uint8_t>(entity, 0x150)) * g_15208b8;
        amount = _mm_min_ps(amount, _mm_set1_ps(limit));
        Unk_Vec4 impulse = _mm_mul_ps(amount, _mm_mul_ps(UnkV_RecipNR(distance), delta));
        sub_08d5100(static_cast<Unk_ContactListener*>(body), entity, &closest, &impulse);
    }
}

// @func 0x008d5670
void sub_08d5670(void* body, uint32_t index, const __m128* linear, const __m128* angular)
{
    Unk_915Impulse& out = Impulse(body, index);
    out.linear = _mm_add_ps(out.linear, *linear);
    out.angular = _mm_add_ps(out.angular, *angular);
}

static inline __m128 RotateDirection(__m128 q, __m128 v, bool inverse)
{
    __m128 w2 = UnkV_Splat3(_mm_mul_ps(q, q));
    __m128 r = _mm_add_ps(_mm_mul_ps(q, _mm_dp_ps(q, v, 0x7f)), _mm_mul_ps(v, _mm_sub_ps(w2, g_1c06690[0x10])));
    __m128 a = _mm_mul_ps(_mm_permute_ps(v, 0xd2), _mm_permute_ps(q, 0xc9));
    __m128 b = _mm_mul_ps(_mm_permute_ps(v, 0xc9), _mm_permute_ps(q, 0xd2));
    __m128 cross = inverse ? _mm_sub_ps(b, a) : _mm_sub_ps(a, b);
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), cross), r);
    return _mm_add_ps(r, r);
}

// @func 0x008d56a0
void sub_08d56a0(void* body, Unk_HkRigidBody* parent)
{
    uint32_t count = sub_08d2850(body);
    __m128*& offsets = Field<__m128*>(body, 0x98);
    if (!parent) {
        memset(offsets, 0, count * sizeof(*offsets));
        if (Ragdoll(body))
            sub_093ba30(Ragdoll(body), NULL, 0);
        return;
    }
    if (!offsets || !Ragdoll(body))
        return;
    const __m128* motion = &Field<__m128>(parent, 0x1b0);
    if (count) {
        __m128 scale = g_1c06690[2];
        __m128 inv = _mm_rcp_ps(scale);
        inv = _mm_mul_ps(inv, _mm_sub_ps(_mm_set1_ps(2.0f), _mm_mul_ps(scale, inv)));
        __m128 oldPos = motion[0], newPos = motion[1], oldRot = motion[2], newRot = motion[3];
        for (uint32_t i = 0; i < count; ++i) {
            Unk_HkRigidBody* entity = Bodies(Ragdoll(body))[i];
            __m128 position = entity->field_1a0;
            __m128 local = RotateDirection(oldRot, _mm_sub_ps(position, oldPos), true);
            local = _mm_mul_ps(_mm_mul_ps(local, inv), scale);
            __m128 moved = _mm_add_ps(RotateDirection(newRot, local, false), newPos);
            __m128 delta = _mm_mul_ps(_mm_set1_ps(Field<float>(&g_16982c0, 0x59c)), _mm_sub_ps(moved, position));
            __m128 velocity = _mm_add_ps(_mm_sub_ps(Field<__m128>(entity, 0x230), offsets[i]), delta);
            sub_0f69180(entity);
            void* rigidMotion = &Field<uint8_t>(entity, 0x150);
            typedef void (*SetVelocity)(void*, const __m128*);
            Field<SetVelocity>(Field<void*>(rigidMotion, 0), 0x88)(rigidMotion, &velocity);
            offsets[i] = delta;
        }
    }
    sub_093ba30(Ragdoll(body), motion, 0);
}

// @func 0x008d59b0
void sub_08d59b0(void* body, uint32_t index)
{
    Field<uint32_t>(body, 0xa4) = index;
    if (Ragdoll(body)) {
        sub_0948a80();
        SetBodyNames(body);
        sub_0948a90();
    }
}

// @func 0x008d5aa0
bool sub_08d5aa0(void* body)
{
    if (!Ragdoll(body))
        return true;
    uint32_t count = sub_08d2850(body);
    sub_08e4320();
    for (uint32_t i = 0; i < count; ++i) {
        void* island = Field<void*>(Bodies(Ragdoll(body))[int32_t(i)], 0x128);   // int index (movsxd)
        if (island && (Field<uint8_t>(island, 0x32) & 1)) {
            sub_08e43c0();
            return false;
        }
    }
    sub_08e43c0();
    return true;
}

// @func 0x008d5cb0
int32_t sub_08d5cb0(void* body, uint32_t index)
{
    const Unk_JointedBodySkel* skel = Prototype(body);
    int32_t joint = -1;
    for (int32_t i = 0; i < Field<int32_t>(skel, 0x38); ++i) {
        if (uint32_t(skel->field_30[i]) == index) {
            joint = i;
            break;
        }
    }
    const Unk_915Mapper* map = Field<Unk_915Mapper*>(body, 0x20);
    for (int32_t i = 0; i < map->count; ++i)
        if (map->mappings[i].source == joint)
            return map->mappings[i].target;
    for (int32_t i = 0; i < map->chainCount; ++i)
        if (map->chains[i].sourceStart == joint)
            return map->chains[i].targetStart;
    return -1;
}

// @func 0x008d5b20
uint32_t sub_08d5b20(void* body, uint32_t index)
{
    int32_t joint = sub_08d5cb0(body, index);
    if (joint < 0)
        return 0;
    NdGameObject* owner = Owner(body);
    if (!owner)
        return 0;
    void* anim = sub_07dea90(owner);
    void* info = Field<void*>(anim, 0x98);
    if (!info)
        info = Field<void*>(anim, 0x18);
    if (info && Field<Unk_915Joint*>(info, 0x38) && uint32_t(joint) < Field<uint32_t>(info, 0x24))
        return Field<Unk_915Joint*>(info, 0x38)[joint].id;
    return 0;
}

// @func 0x008d5d60
int32_t sub_08d5d60(void* body, int32_t joint)
{
    uint32_t count = sub_08d2850(body);
    for (uint32_t i = 0; i < count; ++i)
        if (sub_08d5cb0(body, i) == joint)
            return i;
    return -1;
}

// @func 0x008d5f70
void CreateRagdoll(void* body)
{
    Ragdoll(body) = sub_093f1a0(Prototype(body), 0, Field<float>(body, 0x88));
    RECON_ASSERT(Ragdoll(body), "m_pRagdoll", JB_FILE, "CreateRagdoll", 0x7ad);
    NdGameObject* owner = Owner(body);
    void* cache = sub_09f88d0(sub_07dcc00(owner));
    sub_093e730(Ragdoll(body), cache, Field<void*>(body, 0x18), owner, Field<uint8_t>(body, 0xae));
}


static inline RigidBody* ContactHandle(void* body, Unk_HkRigidBody* entity)
{
    uint32_t i = GetBodyIndex(body, entity);
    return Handles(body) ? Handles(body) + i : NULL;
}

// @func 0x008d8560
void sub_08d8560(void* body, Unk_HkRigidBody* entity, Unk_HkRigidBody* other, const Unk_ContactCallbackInfo& info)
{
    RigidBody* handle = ContactHandle(body, entity);
    if (Unk_PhysFx* fx = Field<Unk_PhysFx*>(handle, 0x48))
        sub_09336b0(fx, handle, entity, other, info);
}

// @func 0x008d85c0
void sub_08d85c0(void* body, Unk_HkRigidBody* entity, Unk_HkRigidBody* other, const Unk_ContactCallbackInfo& info)
{
    RigidBody* handle = ContactHandle(body, entity);
    if (Unk_PhysFx* fx = Field<Unk_PhysFx*>(handle, 0x48))
        sub_0933920(fx, handle, entity, other, info);
}

// @func 0x008d8620
void sub_08d8620(void* body, Unk_HkRigidBody* entity, Unk_HkRigidBody* other, const Unk_PairRemovedInfo& info)
{
    RigidBody* handle = ContactHandle(body, entity);
    if (Unk_PhysFx* fx = Field<Unk_PhysFx*>(handle, 0x48))
        sub_0933d40(fx, handle, entity, other, info);
}

// @func 0x008d8680
uint32_t sub_08d8680(void*)
{
    return g_15208f8;
}

// @func 0x008d8690
bool sub_08d8690(void*)
{
    return g_16980f0;
}

// @func 0x008d86a0
void sub_08d86a0(Unk_ContactListener* body)
{
    if (!Ragdoll(body))
        return;
    uint32_t count = Field<uint32_t>(Ragdoll(body), 0x28);
    for (uint32_t i = 0; i < count; ++i) {
        void* constraint = Constraints(Ragdoll(body))[int32_t(i)];   // int index (movsxd)
        if (constraint && Field<void*>(constraint, 0x10))
            sub_0f75700(g_16982c0.m_pWorld, constraint);
    }
}

// @func 0x008d8710
const char* sub_08d8710(const Unk_ArtSkel* info, uint32_t index)
{
    if (index >= Field<uint32_t>(info, 0x24))
        return NULL;
    // Q14: the name pointer at +8 of each 16-byte record, indexed as a pointer array.
    return ((const char* const*)(info->field_38 + 8))[size_t(index) * 2];
}

// @func 0x008d8730
void sub_08d8730(void*)
{
}

static inline void RelocatePointer(void* base, size_t offset, ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t& ptr = Field<uintptr_t>(base, offset);
    if (ptr && ptr >= lo && ptr < hi)
        ptr += delta;
}

// @func 0x008d8740
void sub_08d8740(void* body, ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    RelocatePointer(body, 0x40, delta, lo, hi);
    RelocatePointer(body, 0x48, delta, lo, hi);
    if (Handles(body)) {
        uint32_t count = sub_08d2850(body);
        for (uint32_t i = 0; i < count; ++i) {
            RigidBody& handle = Handles(body)[i];
            RelocateHandle(handle, delta, reinterpret_cast<void*>(lo), reinterpret_cast<void*>(hi));
            RelocatePointer(&handle, 0x48, delta, lo, hi);
        }
    }
    RelocatePointer(body, 0x58, delta, lo, hi);
    RelocatePointer(body, 0x28, delta, lo, hi);
    RelocatePointer(body, 0x98, delta, lo, hi);
}

// @func 0x008d8860
bool sub_08d8860(int32_t joint, int32_t ancestor, const Unk_AnimDataSub28* cache)
{
    while (joint != ancestor) {
        joint = sub_09f6e20(cache, joint);
        if (joint < 0)
            return false;
    }
    return true;
}

// @func 0x008da690
Unk_ContactListener* sub_08da690(Unk_HkRigidBody* entity)
{
    uint32_t data = Field<uint32_t>(entity, 0x18);
    if ((data & 3) != 2)
        return NULL;
    uint32_t index = (data >> 2) & 0x3ff;
    if (index == 0x3ff || index >= sub_0921c70())
        return NULL;
    Unk_955Owner* composite = GetJointedBodyOwner(index, true);
    if (!composite)
        return NULL;
    uint32_t jointed = (data >> 12) & 0x3f;
    RECON_ASSERT(jointed < composite->count, "data.m_jointedIndex < pCompBody->GetNumJointedBodies()",
                 JB_FILE, "HavokBodyToJointedBody", 0xb89);
    return composite->bodies && composite->count > jointed ? composite->bodies[jointed] : NULL;
}

// @func 0x008da760
void sub_08da760(void* body, uint32_t value)
{
    // The byte is compared after a zero extension in the callee [V 0x8da771].
    if ((uint8_t)value != Field<uint8_t>(body, 0xb8)) {
        Field<uint8_t>(body, 0xb8) = value;
        if (Ragdoll(body)) {
            sub_0948a80();
            SetBodyNames(body);
            sub_0948a90();
        }
    }
}

// @func 0x008da860
void sub_08da860(void* body, void* settings, float time)
{
    if (settings == Field<void*>(body, 0x70) || Field<uint8_t>(body, 0xb7))
        return;
    Field<void*>(body, 0x70) = settings;
    if (Ragdoll(body)) {
        Field<float>(body, 0x78) = time;
        sub_08e3df0();
        if (Field<void*>(body, 0x70))
            sub_08d6d90(body);
        else
            sub_08da8c0(body);
        sub_08e40f0();
    } else {
        Field<float>(body, 0x78) = 0;
    }
}

// @func 0x008dace0
void sub_08dace0(void* motor, const void* settings)
{
    float force = Field<float>(settings, 0x20);
    Field<float>(motor, 0x10) = -force;
    Field<float>(motor, 0x14) = force;
    if (Field<uint8_t>(motor, 0xc) == 1) {
        Field<float>(motor, 0x18) = Field<float>(settings, 0x24);
        Field<float>(motor, 0x1c) = Field<float>(settings, 0x28);
        Field<float>(motor, 0x24) = Field<float>(settings, 0x1c);
        Field<float>(motor, 0x20) = Field<float>(settings, 0x18);
    }
}

// INFERRED: the motor's +0x18/+0x1c limits travel as one 8-byte value passed by copy (one qword
// load, two dword stores) [V 0x8dad4a].
struct Unk_MotorPair18 { uint32_t m_0, m_4; };
static inline void SetMotorPair18(void* motor, Unk_MotorPair18 pair)
{
    Field<uint32_t>(motor, 0x18) = pair.m_0;
    Field<uint32_t>(motor, 0x1c) = pair.m_4;
}

// @func 0x008dad20
void sub_08dad20(void* motor, const void* source)
{
    if (!motor || !source)
        return;
    float force = Field<float>(source, 0x14);
    Field<float>(motor, 0x10) = -force;
    Field<float>(motor, 0x14) = force;
    if (Field<uint8_t>(motor, 0xc) == 1) {
        // Q14: the pair is passed by value: one 8-byte load, two dword stores.
        SetMotorPair18(motor,Field<Unk_MotorPair18>(source, 0x18));
        Field<float>(motor, 0x24) = Field<float>(source, 0x24);
        Field<float>(motor, 0x20) = Field<float>(source, 0x20);
    }
}

// @func 0x008db150
void sub_08db150(void* frames, const void* settings, float weight)
{
    for (size_t i = 0; i < 2; ++i) {
        Unk_HkTransform& transform = Field<Unk_HkTransform>(frames, 0x10 + i * 0x40);
        __m128 rotation;
        sub_0e22970(&rotation, &transform);
        __m128 target = *Field<const __m128*>(settings, 0x30 + i * 8);
        __m128 factor = _mm_set1_ps(weight);
        sub_0e22a40(&rotation, &rotation, &target, &factor);
        sub_0e20300(transform.m_col, &rotation);
    }
}

// @func 0x008db220
void sub_08db220(void* frames, const void* reference, float weight)
{
    for (size_t offset = 0x10; offset <= 0x50; offset += 0x40) {
        Unk_HkTransform& transform = Field<Unk_HkTransform>(frames, offset);
        __m128 rotation, target;
        sub_0e22970(&rotation, &transform);
        sub_0e22970(&target, &Field<Unk_HkTransform>(reference, offset));
        __m128 factor = _mm_set1_ps(weight);
        sub_0e22a40(&rotation, &rotation, &target, &factor);
        sub_0e20300(transform.m_col, &rotation);
    }
}

static inline uint32_t ConstraintType(void* data)
{
    typedef uint32_t (*GetType)(void*);
    return Field<GetType>(Field<void*>(data, 0), 0x60)(data);
}
static inline void BlendValue(void* data, const void* reference, size_t offset, float weight)
{
    float& value = Field<float>(data, offset);
    value = (1.0f - weight) * value + weight * Field<float>(reference, offset);
}
static inline void* BodyConstraint(const Unk_JointedBodySkel* skel, uint32_t i)
{
    return i > 0 && i <= Field<uint32_t>(skel, 0x28) ? Constraints(skel)[i - 1] : NULL;
}
static inline float BlendWeight(void* body)
{
    float time = Field<float>(body, 0x78);
    if (!(time > 0))
        return 1.0f;
    float weight = Field<float>(&g_16982c0, 0x5a0) / time;
    return weight > 1 ? 1 : weight;
}

// @func 0x008dad70
void sub_08dad70(void* body)
{
    float weight = BlendWeight(body);
    uint32_t count = sub_08d2850(body);
    for (uint32_t i = 0; i < count; ++i) {
        sub_08d5b20(body, i);
        void* constraint = BodyConstraint(Ragdoll(body), i);
        void* proto = BodyConstraint(Prototype(body), i);
        if (!constraint)
            continue;
        void* data = Field<void*>(constraint, 0x18);
        void* reference = Field<void*>(proto, 0x18);
        uint32_t type = ConstraintType(data);
        if (type != 7 && type != 2)
            continue;
        sub_08db220(&Field<uint8_t>(data, 0x20), &Field<uint8_t>(reference, 0x20), weight);
        if (type == 2) {
            BlendValue(data, reference, 0xe8, weight);
            BlendValue(data, reference, 0xec, weight);
        } else {
            BlendValue(data, reference, 0x14c, weight);
            BlendValue(data, reference, 0x15c, weight);
            BlendValue(data, reference, 0x160, weight);
            BlendValue(data, reference, 0x134, weight);
            BlendValue(data, reference, 0x138, weight);
        }
    }
}

// Base vtable 0x14e72f0. Empty callbacks and constant results are present in the image.
// @func 0x008db510
void sub_08db510(void*)
{
}

// @func 0x008db520
void sub_08db520(void* body)
{
    ::operator delete(body);
}

// @func 0x008db530
void* sub_08db530(void*)
{
    return NULL;
}

// @func 0x008db540
void* sub_08db540(void*)
{
    return NULL;
}

// @func 0x008db550
void sub_08db550(void*)
{
}

// @func 0x008db560
void sub_08db560(void*)
{
}

// @func 0x008db570
void sub_08db570(void*, Unk_HkRigidBody*, const Unk_Vec4&)
{
}

// @func 0x008db580
void sub_08db580(void*)
{
}

// @func 0x008db590
bool sub_08db590(void*)
{
    return false;
}


struct Unk_915Reload {
    void* previous;
    void* root;
    const char* name;
};

static inline Unk_955Owner* CompositeWithRagdoll(Process* process)
{
    if (!(Field<uint8_t>(process, 0x40) & 1))
        return NULL;
    uint32_t type = Field<uint32_t>(g_1646278, 0x14);
    uint64_t bits = Field<uint64_t>(Field<void*>(process, 0x38), 0x20 + (type >> 6) * 8);
    if (!(bits & (uint64_t(1) << (type & 63))))
        return NULL;
    NdGameObject* owner = sub_07dbfd0(process);
    void* draw = sub_07e0050(owner);
    return draw && Field<uint32_t>(draw, 0x20) ? Field<Unk_955Owner*>(owner, 0x210) : NULL;
}

static inline void ReloadRagdoll(void* body, void* root)
{
    void* ragdoll = sub_0ffa970(root, "RagdollInstance", NULL);
    void* forward = sub_0ffa970(root, "ToRagdollMapping", NULL);
    void* reverse = sub_0ffa970(root, "FromRagdollMapping", NULL);
    typedef void (*Reload)(void*, void*, void*, void*);
    Field<Reload>(Field<void*>(body, 0), 0x80)(body, ragdoll, &Field<uint8_t>(forward, 0x10),
                                               &Field<uint8_t>(reverse, 0x10));
}

// @func 0x008db830
static bool sub_08db830(Process* process, void* data)
{
    Unk_915Reload* reload = static_cast<Unk_915Reload*>(data);
    Unk_955Owner* composite = CompositeWithRagdoll(process);
    if (composite && composite->bodies && composite->count) {
        void* body = composite->bodies[0];
        if (body && Prototype(body) == reload->previous)
            ReloadRagdoll(body, reload->root);
    }
    return true;
}

// @func 0x008db920
static bool sub_08db920(Process* process, void* data)
{
    Unk_915Reload* reload = static_cast<Unk_915Reload*>(data);
    char path[256];
    sprintf(path, "looseRagdoll.%s", reload->name);
    uint32_t id = StringToStringId(path, true);
    if (Unk_955Owner* composite = CompositeWithRagdoll(process)) {
        for (uint32_t i = 0; i < composite->count; ++i) {
            void* body = composite->bodies ? composite->bodies[i] : NULL;
            if (body && Field<uint32_t>(body, 0x68) == id)
                ReloadRagdoll(body, reload->root);
        }
    }
    return true;
}

// @func 0x008db300
static void ReloadJointedBody(int32_t argc, char** argv)
{
    if (argc < 2 || !sub_08e4250())
        return;
    Unk_AllocContext context = {8};
    PushAllocator(&context, "", 0, "");
    char path[512];
    sprintf(path, "%s/build/%s/temp/%s.hkb", &Field<char>(g_1524a70.field_00, 0x918), "ps4", argv[1]);
    Unk_915LoadOptions options = {};
    if (void* resource = sub_0ffb970(path, NULL, options)) {
        typedef void* (*GetContents)(void*, const char*, void*);
        typedef void* (*GetRegistry)(void*);
        GetContents contents = Field<GetContents>(Field<void*>(resource, 0), 0x38);
        const char* type = sub_0e27610(sub_0ff6980());
        void* registry = Field<GetRegistry>(Field<void*>(g_1c1f6d0, 0), 0x20)(g_1c1f6d0);
        void* root = contents(resource, type, registry);
        auto instance = static_cast<Unk_931Instance*>(sub_0ffa970(root, "RagdollInstance", NULL));
        sub_08f9460(instance, argv[1], 1);
        Unk_ArtSkel* art = sub_09d14d0(StringToStringId(argv[1], true));
        void* proto = art ? Field<void*>(art, 0x48) : const_cast<void*>(sub_08eb0a0(StringToStringId(argv[1], true)));
        if (proto) {
            void*& old = Field<void*>(proto, 8);
            Unk_915Reload reload = {sub_0ffa970(old, "RagdollInstance", NULL), root, argv[1]};
            sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_08db830, &reload);
            old = root;
        }
        Unk_915Reload loose = {NULL, root, argv[1]};
        sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_08db920, &loose);
    }
    PopAllocator();
}

// @func 0x008dba90
void sub_08dba90()
{
    sub_09ada40(&g_169811f, "reloadjointedbody", reinterpret_cast<Unk_CmdHandler>(ReloadJointedBody), NULL, true);
}

// @func 0x008d6830
bool sub_08d6830(void* body)
{
    return Field<bool>(body, 0xb6);
}

// @func 0x008d75e0
void sub_08d75e0()
{
}

// @func 0x008d75f0
void sub_08d75f0()
{
}

// @func 0x008d7600
void sub_08d7600(void* body)
{
    Unk_JointedBodySkel* skel = Ragdoll(body);
    if (!skel)
        return;
    for (uint32_t i = 0; i < skel->m_numBodies; ++i) {
        uint64_t& data = Field<uint64_t>(Bodies(skel)[i], 0x18);
        data = (data & 0xfffff003u) | 0xffc;
    }
    sub_08d28a0(body);
    sub_0e164e0(skel);
    sub_08e3000(reinterpret_cast<Unk_HkRigidBody*>(Ragdoll(body)), 0);
    Ragdoll(body) = NULL;
    uint32_t count = sub_08d2850(body);
    for (uint32_t i = 0; i < count; ++i) {
        RigidBody& handle = Handles(body)[i];
        Field<void*>(&handle, 0x40) = NULL;
        Field<void*>(Probe(handle), 0x48) = NULL;
        Field<void*>(Probe(handle), 0x40) = NULL;
    }
}

// @func 0x008d7790
void sub_08d7790(void* body)
{
    uint32_t count = sub_08d2850(body);
    for (uint32_t i = 0; i < count; ++i)
        sub_0a6c750(Handles(body) ? Handles(body) + i : NULL);
}

// @func 0x008d7700
void sub_08d7700(void* body)
{
    if (MotionType(body) == 2 || MotionType(body) == 3)
        sub_08d7790(body);
}

struct Unk_915Group {
    uint32_t* ids;
    uint32_t count;
    const void* settings;
};

static inline const void* JointSettings(void* body, uint32_t id)
{
    void* config = Field<void*>(body, 0x70);
    const Unk_915Group* groups = Field<Unk_915Group*>(config, 0);
    for (uint32_t i = 0; i < Field<uint32_t>(config, 8); ++i)
        for (uint32_t j = 0; j < groups[i].count; ++j)
            if (groups[i].ids[j] == id)
                return groups[i].settings;
    return NULL;
}

static inline void BlendAngle(void* data, size_t offset, const void* settings, size_t angleOffset, float weight)
{
    float angle = Field<float>(settings, angleOffset) / 180.0f * 3.14159274f;
    float& value = Field<float>(data, offset);
    value = (1.0f - weight) * value + weight * angle;
}

// @func 0x008d80f0
void sub_08d80f0(void* body)
{
    if (!Ragdoll(body))
        return;
    if (!Field<void*>(body, 0x70)) {
        sub_08dad70(body);
        return;
    }
    float weight = BlendWeight(body);
    uint32_t count = sub_08d2850(body);
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t id = sub_08d5b20(body, i);
        void* constraint = BodyConstraint(Ragdoll(body), i);
        if (!constraint)
            continue;
        const void* settings = JointSettings(body, id);
        if (!settings)
            continue;
        void* data = Field<void*>(constraint, 0x18);
        uint32_t type = ConstraintType(data);
        if (type != 7 && type != 2)
            continue;
        sub_08db150(&Field<uint8_t>(data, 0x20), settings, weight);
        if (type == 2) {
            BlendAngle(data, 0xe8, settings, 0x54, weight);
            BlendAngle(data, 0xec, settings, 0x58, weight);
        } else {
            BlendAngle(data, 0x14c, settings, 0x40, weight);
            BlendAngle(data, 0x15c, settings, 0x44, weight);
            BlendAngle(data, 0x160, settings, 0x48, weight);
            BlendAngle(data, 0x134, settings, 0x4c, weight);
            BlendAngle(data, 0x138, settings, 0x50, weight);
        }
    }
}

static inline void ChangeMass(Unk_HkRigidBody* entity, float mass, bool inverse)
{
    typedef void (*GetTensor)(void*, __m128*);
    typedef void (*SetTensor)(void*, const __m128*);
    typedef void (*SetMass)(void*, float);
    typedef void (*SetInvMass)(void*, __m128);
    bool dynamic = Dynamic(entity);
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

// @func 0x008d6d90
void sub_08d6d90(void* body)
{
    uint32_t count = sub_08d2850(body);
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t id = sub_08d5b20(body, i);
        auto entity = static_cast<Unk_HkRigidBody*>(sub_08d4bb0(body, i));
        void* constraint = BodyConstraint(Ragdoll(body), i);
        const void* settings = JointSettings(body, id);
        if (!settings)
            continue;
        ChangeMass(entity, Field<float>(settings, 0), false);
        Field<uint16_t>(entity, 0x214) = Field<uint16_t>(settings, 6);
        Field<uint16_t>(entity, 0x216) = Field<uint16_t>(settings, 0xa);
        sub_0f6b5d0(entity, Field<float>(settings, 0xc));
        sub_0f6b5f0(entity, Field<float>(settings, 0x10));
        if (constraint) {
            void* data = Field<void*>(constraint, 0x18);
            switch (ConstraintType(data)) {
            case 2:
                sub_08dace0(Field<void*>(data, 0xd0), settings);
                Field<float>(data, 0xe0) = Field<float>(settings, 0x14);
                break;
            case 7:
                for (size_t offset = 0x100; offset <= 0x110; offset += 8)
                    sub_08dace0(Field<void*>(data, offset), settings);
                sub_0f618f0(data, Field<float>(settings, 0x14));
                break;
            }
        }
    }
    if (Field<float>(body, 0x78) <= 0)
        sub_08d80f0(body);
}

// @func 0x008da8c0
void sub_08da8c0(void* body)
{
    uint32_t count = sub_08d2850(body);
    for (uint32_t i = 0; i < count; ++i) {
        auto entity = static_cast<Unk_HkRigidBody*>(sub_08d4bb0(body, i));
        void* constraint = BodyConstraint(Ragdoll(body), i);
        const Unk_HkRigidBody* source = Bodies(Prototype(body))[i];
        void* proto = BodyConstraint(Prototype(body), i);
        ChangeMass(entity, Field<float>(source, 0x22c), true);
        Field<uint16_t>(entity, 0x214) = Field<uint16_t>(source, 0x214);
        Field<uint16_t>(entity, 0x216) = Field<uint16_t>(source, 0x216);
        sub_0f6b5d0(entity, Field<float>(source, 0xcc));
        sub_0f6b5f0(entity, Field<float>(source, 0xd0));
        if (constraint) {
            void* data = Field<void*>(constraint, 0x18);
            void* reference = Field<void*>(proto, 0x18);
            switch (ConstraintType(data)) {
            case 2:
                sub_08dad20(Field<void*>(data, 0xd0), Field<void*>(reference, 0xd0));
                Field<float>(data, 0xe0) = Field<float>(reference, 0xe0);
                break;
            case 7:
                for (size_t offset = 0x100; offset <= 0x110; offset += 8)
                    sub_08dad20(Field<void*>(data, offset), Field<void*>(reference, offset));
                sub_0f618f0(data, Field<float>(reference, 0x128));
                break;
            }
        }
    }
    if (Field<float>(body, 0x78) <= 0)
        sub_08dad70(body);
}


// @func 0x008d6840
void PhysicalizeInternal(Unk_14e87b8* body, void*)
{
    RECON_ASSERTF(!Ragdoll(body), "!m_pRagdoll", JB_FILE, "PhysicalizeInternal", 0x80e,
                  "Trying to physicalize object that is already physicalized!");
    body->vf_b0();
    RECON_ASSERT(Ragdoll(body), "m_pRagdoll", JB_FILE, "PhysicalizeInternal", 0x815);
    body->vf_c0();
    SetBodyNames(body);
    sub_08d2860(body);
    sub_093b940(Ragdoll(body), Field<float>(body, 0x8c), 1.0f, 0.0f);
    Field<uint8_t>(body, 0xa9) = Field<uint8_t>(body, 0xaa) = 0;
    for (uint32_t i = 0; i < sub_08d2850(body); ++i) {
        Unk_HkRigidBody* entity = Bodies(Ragdoll(body))[i];
        uint32_t group = sub_07e53d0(Owner(body));
        uint32_t& filter = Field<uint32_t>(entity, 0x4c);
        filter = (filter & 0xfffff) | (group << 20);
    }
    sub_08d1880(Ragdoll(body), Pose(body), Owner(body));
    sub_08d1ef0(Ragdoll(body), Field<uint32_t>(body, 0x84));
    Field<uint8_t>(body, 0xaf) = 0;
    if (MotionType(body) == 7) {
        Unk_JointedBodySkel* skel = Ragdoll(body);
        typedef int32_t (*Quality)(void*);
        typedef uint8_t (*Priority)(void*);
        int32_t quality = Field<Quality>(Field<void*>(body, 0), 0xa0)(body);
        uint8_t priority = Field<Priority>(Field<void*>(body, 0), 0xa8)(body);
        SetMotionTypePhysical(skel, quality, priority * 2 + 1);
    }
    Field<float>(body, 0x78) = 0;
    if (Field<void*>(body, 0x70))
        sub_08d6d90(body);
    Unk_JointedBodySkel* skel = Ragdoll(body);
    Unk_HkWorld* world = g_16982c0.m_pWorld;
    AddRagdollToWorld(skel, world, &Field<uint8_t>(body, 0xb0), body->vf_c8());
    if (MotionType(body) == 6 || MotionType(body) == 7)
        MotionType(body) -= 4;
    if (Field<uint8_t>(&g_16982c0, 0x60d)) {
        for (uint32_t i = 0; i < sub_08d2850(body); ++i) {
            Unk_HkRigidBody* entity = static_cast<Unk_HkRigidBody*>(sub_08d4bb0(body, i));
            if (Field<void*>(entity, 0x10) && Dynamic(entity)) {
                void* action = Unk_HkReferencedObject::operator new(0x58);
                sub_08e9440(action, entity);
                sub_0f75440(g_16982c0.m_pWorld, action);
                static_cast<Unk_HkReferencedObject*>(action)->sub_0e26d90();
            }
        }
    }
    if (Field<uint8_t>(body, 0xb9)) {
        Process* process = Field<Unk_ProcessHandle>(body, 0x30).m_pRec->m_pProcess;
        if (g_177157b | g_177157c)
            CheckProcessAccessConflict(process);
        if (g_177157d)
            RecordProcessAccess(process, "", 0, "");
        _mm_lfence();
        process->field_46 = 1;
        _mm_sfence();
        Field<uint16_t>(Field<void*>(process, 0x210), 0) |= 0x20;
    }
}

// @func 0x008d7160
void sub_08d7160(Unk_14e87b8* body, Unk_JointedBodySkel* skel, void* forward, void* reverse)
{
    Field<uint8_t>(body, 0xb7) = 1;
    Field<void*>(body, 0x70) = NULL;
    const Unk_JointedBodySkelB* skeleton = skel->field_40;
    uint32_t count = sub_08d26c0(body);
    // The old skeleton count is still installed at the allocation and split.
    if (count != uint32_t(skeleton->m_count)) {
        Unk_AllocContext context = {8};
        Pose(body) = static_cast<Unk_HkQsTransform*>(sub_0c811e0((count * 2) * sizeof(Unk_HkQsTransform), &context));
        Pose(body, 0x48) = Pose(body) + sub_08d26c0(body);
    }
    Field<uint32_t>(body, 0x80) = sub_08d13e0(skel);
    void* cache = sub_09f88d0(sub_07dcc00(Owner(body)));
    for (size_t offset = 0x40; offset <= 0x48; offset += 8) {
        Unk_HkQsTransform* pose = Pose(body, offset);
        NdGameObject* owner = Owner(body);
        sub_093db90(cache, skeleton, pose, forward, owner, Field<uint8_t>(body, 0xae));
    }
    body->m_pSkel = skel;
    Field<void*>(body, 0x18) = forward;
    Field<void*>(body, 0x20) = reverse;
    Field<const Unk_JointedBodySkelB*>(body, 0x10) = skeleton;
    if (Ragdoll(body)) {
        bool sleeping = sub_08d5aa0(body);
        if (MotionType(body) == 3)
            MotionType(body) = 7;
        sub_08e3df0();
        body->vf_98();
        typedef void (*Physicalize)(void*, void*);
        Field<Physicalize>(Field<void*>(body, 0), 0x90)(body, cache);
        if (!sleeping)
            for (uint32_t i = 0; i < sub_08d2850(body); ++i)
                sub_0f69180(Bodies(Ragdoll(body))[i]);
        sub_08d2fa0(body);
        sub_08e40f0();
    }
}

static inline void NotifyContact(Unk_ContactListener* listener, Unk_HkRigidBody* entity, __m128 point)
{
    sub_08e22c0(&point);
    reinterpret_cast<Unk_14e87b8*>(listener)->vf_70(entity, Unk_Vec4(point));
}

// @func 0x008da310
void sub_08da310(const void* event)
{
    Unk_HkRigidBody* a = Unk_RootOwner(Field<const Unk_HkCdBody*>(event, 0));
    Unk_HkRigidBody* b = Unk_RootOwner(Field<const Unk_HkCdBody*>(event, 8));
    bool second = (Field<uint32_t>(b, 0x18) & 3) == 2;
    uint32_t data = Field<uint32_t>(a, 0x18);
    if ((data & 3) == 2 && ((data >> 2) & 0x3ff) != 0x3ff) {
        const __m128* contact = Field<__m128*>(event, 0x20);
        __m128 pos = _mm_add_ps(contact[0], _mm_mul_ps(contact[1], UnkV_Splat3(contact[1])));
        if (Unk_ContactListener* listener = sub_08da690(a))
            NotifyContact(listener, a, pos);
    }
    if (second)
        if (Unk_ContactListener* listener = sub_08da690(b))
            NotifyContact(listener, b, *Field<__m128*>(event, 0x20));
}

// Name lookup used to select the two game ragdoll mappings, also inlined into InitJointedBodies.
// @func 0x008d9ca0
void* sub_08d9ca0(void* resource, const char* name, const void** type, const void* previous)
{
    int32_t i = 0;
    if (previous) {
        while (i < Field<int32_t>(resource, 8)) {
            void* entry = Field<void*>(resource, 0);
            if (Field<void*>(entry, size_t(i++) * 0x18 + 0x10) == previous)
                break;
        }
    }
    for (; i < Field<int32_t>(resource, 8); ++i) {
        size_t offset = size_t(i) * 0x18;
        uintptr_t tag = Field<uintptr_t>(Field<void*>(resource, 0), offset) & ~uintptr_t(1);
        if (tag && !sub_0e1d5a0(name, reinterpret_cast<const char*>(tag))) {
            *type = sub_0e34d30(&Field<void*>(Field<void*>(resource, 0), offset + 0x10));
            return Field<void*>(Field<void*>(resource, 0), offset + 0x10);
        }
    }
    return NULL;
}


template<class T> struct Unk_915Array {
    T* data;
    int32_t count;
    uint32_t capacity;
    void Init(T* storage = NULL, uint32_t slots = 0)
    {
        data = storage;
        count = 0;
        capacity = slots | 0x80000000u;
    }
    void Reserve(int32_t n)
    {
        if (n > int32_t(capacity & 0x3fffffff))
            sub_0e1bfd0(&g_1c06680, this, n, sizeof(T));
    }
    T& Append()
    {
        if (count == int32_t(capacity & 0x3fffffff))
            sub_0e1c080(&g_1c06680, this, sizeof(T));
        return data[count++];
    }
    void FreeStorage()
    {
        count = 0;
        if (!(capacity & 0x80000000u))
            g_1c06680.m_vptr->vf_28(&g_1c06680, data, (capacity & 0x3fffffff) * sizeof(T));
    }
};

template<class T> struct Unk_915Temporary : Unk_915Array<T> {
    void* buffer;
    int32_t slots;
    explicit Unk_915Temporary(int32_t n) : slots(n)
    {
        buffer = AllocatePose((n * sizeof(T) + 127) & ~127);
        this->Init(static_cast<T*>(buffer), n);
    }
    ~Unk_915Temporary()
    {
        if (this->data == buffer)
            this->count = 0;
        ReleasePose(buffer, (slots * sizeof(T) + 127) & ~127);
        this->FreeStorage();
    }
};

struct Unk_915Bone {
    void* name;
    uint8_t lockTranslation;
    uint8_t pad_09[7];
};

static inline void SetReference(void*& slot, void* value)
{
    if (value)
        sub_0e26c80(value);
    if (slot)
        static_cast<Unk_HkReferencedObject*>(slot)->sub_0e26d90();
    slot = value;
}

// Build one direction of the selected subtree's animation / ragdoll mapping.
static inline Unk_915Mapper* SubtreeMapper(const Unk_915Mapper* source, void* skeleton, bool reverse,
                                         int32_t root, const Unk_AnimDataSub28* cache,
                                         const int32_t* remap, const uint8_t* selected)
{
    auto dest = static_cast<Unk_915Mapper*>(tls_m018->m_pHeap->BlockAlloc(0x80));
    sub_0e10ed0(dest);
    size_t animOffset = reverse ? 8 : 0;
    SetReference(Field<void*>(dest, animOffset), Field<void*>(source, animOffset));
    SetReference(Field<void*>(dest, animOffset ^ 8), skeleton);
    memcpy(&Field<uint8_t>(dest, 0x40), &Field<uint8_t>(source, 0x40), 0x31);
    Field<uint32_t>(dest, 0x74) = Field<uint32_t>(source, 0x74);
    for (int32_t i = 0; i < source->count; ++i) {
        const Unk_915Mapping& entry = source->mappings[i];
        if (!sub_08d8860(reverse ? entry.target : entry.source, root, cache))
            continue;
        Unk_915Mapping& item = Field<Unk_915Array<Unk_915Mapping>>(dest, 0x10).Append();
        item.source = reverse ? remap[entry.source] : entry.source;
        item.target = reverse ? entry.target : remap[entry.target];
        memcpy(&Field<uint8_t>(&item, 0x10), &Field<uint8_t>(&entry, 0x10), 0x30);
    }
    for (int32_t i = 0; i < source->chainCount; ++i) {
        const Unk_915Chain& chain = source->chains[i];
        if (!sub_08d8860(reverse ? chain.targetStart : chain.sourceStart, root, cache))
            continue;
        Unk_915Chain& item = Field<Unk_915Array<Unk_915Chain>>(dest, 0x20).Append();
        item.sourceStart = reverse ? remap[chain.sourceStart] : chain.sourceStart;
        item.sourceEnd = reverse ? remap[chain.sourceEnd] : chain.sourceEnd;
        item.targetStart = reverse ? chain.targetStart : remap[chain.targetStart];
        item.targetEnd = reverse ? chain.targetEnd : remap[chain.targetEnd];
        memcpy(&Field<uint8_t>(&item, 0x10), &Field<uint8_t>(&chain, 0x10), 0x60);
    }
    const auto& unmapped = Field<Unk_915Array<int16_t>>(source, 0x30);
    auto& out = Field<Unk_915Array<int16_t>>(dest, 0x30);
    for (int32_t i = 0; i < unmapped.count; ++i) {
        int16_t joint = unmapped.data[i];
        if (reverse) {
            if (sub_08d8860(joint, root, cache))
                out.Append() = joint;
        } else if (selected[joint]) {
            out.Append() = remap[joint];
        }
    }
    return dest;
}

// @func 0x008d8890
bool sub_08d8890(Unk_JointedBodySkel* proto, Unk_915Mapper* forward, Unk_915Mapper* reverse, int32_t joint, const Unk_AnimDataSub28* cache, Unk_JointedBodySkel** out, Unk_915Mapper** to, Unk_915Mapper** from)
{
    int32_t root = -1, bone = -1;
    for (int32_t i = 0; i < reverse->count; ++i) {
        const Unk_915Mapping& entry = reverse->mappings[i];
        if (entry.target >= joint && (root == -1 || entry.target < root) && sub_08d8860(entry.target, joint, cache)) {
            bone = entry.source;
            root = entry.target;
        }
    }
    int32_t n = proto->field_40->m_count;
    uint8_t* selected = static_cast<uint8_t*>(__builtin_alloca(n));
    sub_0e13610(proto->field_40, bone, selected, true);
    int32_t count = 0;
    for (int32_t i = 0; i < n; ++i)
        count += selected[i];
    if (!count || count == n) {
        *out = proto;
        *to = forward;
        *from = reverse;
        return false;
    }

    void* skeleton = Unk_HkReferencedObject::operator new(0x78);
    Field<uint16_t>(skeleton, 0xa) = 1;
    Field<void**>(skeleton, 0) = vt_14e73d8 + 2;
    sub_0e1dba0(&Field<void*>(skeleton, 0x10));
    for (size_t offset = 0x18; offset <= 0x68; offset += 0x10)
        Field<Unk_915Array<uint8_t>>(skeleton, offset).Init();
    auto& bones = Field<Unk_915Array<Unk_915Bone>>(skeleton, 0x28);
    auto& parents = Field<Unk_915Array<int16_t>>(skeleton, 0x18);
    auto& pose = Field<Unk_915Array<Unk_HkQsTransform>>(skeleton, 0x38);
    bones.Reserve(count);
    parents.Reserve(count);
    pose.Reserve(count);
    Unk_915Temporary<Unk_HkRigidBody*> entities(count);
    Unk_915Temporary<void*> constraints(count);
    Unk_915Temporary<int32_t> indices(count);
    int32_t* remap = static_cast<int32_t*>(__builtin_alloca((n + 1) * sizeof(int32_t))) + 1;
    // A skeleton root may carry the -1 sentinel as its parent.
    for (int32_t i = -1; i < n; ++i)
        remap[i] = -1;
    for (int32_t i = 0; i < n; ++i) {
        if (!selected[i])
            continue;
        const auto& src = Field<Unk_915Bone*>(proto->field_40, 0x28)[i];
        remap[i] = bones.count;
        Unk_915Bone& dst = bones.Append();
        sub_0e1dba0(&dst.name);
        if (&src != &dst) {
            sub_0e1de90(&dst.name, &src.name);
            dst.lockTranslation = src.lockTranslation;
        }
        parents.Append() = remap[Field<int16_t*>(proto->field_40, 0x18)[i]];
        pose.Append() = Field<Unk_HkQsTransform*>(proto->field_40, 0x38)[i];
        Unk_HkRigidBody* entity = MappedBody(proto, i);
        if (!entity) {
            indices.Append() = -1;
            continue;
        }
        entities.Append() = entity;
        indices.Append() = entities.count - 1;
        sub_0e26c80(entity);
        if (entities.count > 1) {
            void* constraint = BodyConstraint(proto, proto->field_30[i]);
            constraints.Append() = constraint;
            sub_0e26c80(constraint);
        }
    }
    *out = static_cast<Unk_JointedBodySkel*>(Unk_HkReferencedObject::operator new(0x48));
    sub_0e15240(*out, &entities, &constraints, skeleton, &indices);
    static_cast<Unk_HkReferencedObject*>(skeleton)->sub_0e26d90();
    *to = SubtreeMapper(forward, skeleton, false, root, cache, remap, selected);
    *from = SubtreeMapper(reverse, skeleton, true, root, cache, remap, selected);
    return true;
}

// @func 0x008d9d70
uint32_t InitJointedBodies(Process* owner, void** bodies, void* resource, uint32_t count, uint32_t composite, uint32_t first, bool factory, uint32_t id, void* a8, bool a9, bool a10, void* a11, uint32_t flag, uint32_t rootId, float f0, float f1)
{
    uint32_t initialized = 0;
    void* instance = sub_0ffa970(resource, "RagdollInstance", NULL);
    const void* forwardType = NULL;
    const void* reverseType = NULL;
    void* to = sub_08d9ca0(resource, "ToRagdollMapping", &forwardType, NULL);
    void* from = sub_08d9ca0(resource, "FromRagdollMapping", &reverseType, NULL);
    while (instance && to && from) {
        RECON_ASSERT(initialized < count, "numInitialized < numBodies", JB_FILE, "InitJointedBodies", 0xb29);
        if (factory) {
            void* iface = Field<void*>(&g_1524a70, 0xa8);
            typedef void* (*Create)(void*, Process*);
            bodies[initialized] = Field<Create>(Field<void*>(iface, 0), 0)(iface, owner);
        } else {
            bodies[initialized] = ::operator new(0xc0);
            sub_08d2080(bodies[initialized]);
        }
        auto forward = &Field<Unk_915Mapper>(to, forwardType == g_1c045f0 ? 0 : 0x10);
        auto reverse = &Field<Unk_915Mapper>(from, reverseType == g_1c045f0 ? 0 : 0x10);
        auto skel = static_cast<Unk_JointedBodySkel*>(instance);
        bool release = false;
        if (rootId) {
            int32_t joint = sub_07e00e0(owner, rootId);
            if (joint >= 0) {
                auto cache = &Field<Unk_AnimDataSub28>(sub_07dea90(owner), 0x28);
                release = sub_08d8890(skel, forward, reverse, joint, cache, &skel, &forward, &reverse);
            }
        }
        typedef void (*InitBody)(void*, Process*, Unk_JointedBodySkel*, void*, void*, uint32_t, float, float,
                                 uint8_t, uint32_t, void*, bool, bool, void*, uint32_t, uint8_t);
        void* body = bodies[initialized];
        Field<InitBody>(Field<void*>(body, 0), 0x10)(body, owner, skel, forward, reverse, composite, f0, f1,
            uint8_t(first + initialized), id, a8, a9, a10, a11, 0, uint8_t(flag));
        if (release)
            reinterpret_cast<Unk_HkReferencedObject*>(skel)->sub_0e26d90();
        ++initialized;
        instance = sub_0ffa970(resource, "RagdollInstance", skel);
        to = sub_08d9ca0(resource, "ToRagdollMapping", &forwardType, to);
        from = sub_08d9ca0(resource, "FromRagdollMapping", &reverseType, to);
    }
    return initialized;
}


static inline __m128 NormalizeRotation(__m128 q, __m128 fallback, __m128 epsilon)
{
    __m128 d = _mm_dp_ps(q, q, 0xff);
    if (!(d[0] >= epsilon[0]))
        return fallback;
    __m128 r = _mm_rsqrt_ps(d);
    __m128 factor = _mm_sub_ps(_mm_set1_ps(3.0f), _mm_mul_ps(r, _mm_mul_ps(d, r)));
    return _mm_mul_ps(q, _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), factor));
}

static inline __m128 ReciprocalScale(__m128 scale)
{
    __m128 inv = _mm_rcp_ps(scale);
    return _mm_mul_ps(inv, _mm_sub_ps(_mm_set1_ps(2.0f), _mm_mul_ps(scale, inv)));
}

static inline Locator Relative(const Locator& parent, const Locator& world)
{
    return Locator(UnkQ_InvRotate(parent.m_rot.m, _mm_sub_ps(world.m_pos.m, parent.m_pos.m)),
                   UnkQ_Mul(UnkQ_Conj(parent.m_rot.m), world.m_rot.m));
}

// @func 0x008d6080
void InitRagdollPose(void* body)
{
    RECON_ASSERT(Ragdoll(body), "m_pRagdoll", JB_FILE, "InitRagdollPose", 0x7cf);
    __m128 one = g_1c06690[2], identity = g_1c06690[0x1d], epsilon = g_1c06690[0x1f];
    for (uint32_t i = 0; i < uint32_t(Ragdoll(body)->field_40->m_count); ++i) {
        Unk_HkQsTransform& joint = Pose(body)[i];
        if (fabsf(one[0]) >= epsilon[0]) {
            __m128 inv = ReciprocalScale(one);
            joint.m_translation = _mm_mul_ps(inv, joint.m_translation);
            joint.m_scale = _mm_mul_ps(inv, joint.m_scale);
            for (int pass = 0; pass < 2; ++pass) {
                joint.m_rotation = NormalizeRotation(joint.m_rotation, identity, epsilon);
                __m128 small = _mm_cmplt_ps(_mm_dp_ps(joint.m_scale, joint.m_scale, 0x7f), epsilon);
                joint.m_scale = _mm_blendv_ps(joint.m_scale, one, small);
            }
        } else {
            joint.m_translation = _mm_setzero_ps();
            joint.m_rotation = NormalizeRotation(identity, identity, epsilon);
            joint.m_scale = one;
        }
        RECON_ASSERT(sub_0e214a0(&joint), "m_pHavokJoints[ii].isOk()", JB_FILE, "InitRagdollPose", 0x7d4);
    }
    RigidBody* parent = Owner(body)->sub_07cdf20();
    if (!parent || sub_08e1c40()) {
        sub_0e16320(Ragdoll(body), Pose(body));
        return;
    }
    float& dt = Field<float>(&g_16982c0, 0x5a0);
    float& invDt = Field<float>(&g_16982c0, 0x59c);
    float rate = dt != 0 ? invDt : 0;
    for (uint32_t i = 0; i < uint32_t(Ragdoll(body)->field_40->m_count); ++i) {
        Unk_HkRigidBody* entity = MappedBody(Ragdoll(body), i);
        if (!entity)
            continue;
        const Unk_HkQsTransform& joint = Pose(body)[i];
        Locator loc(joint.m_translation, joint.m_rotation);
        Locator previous = Compose(parent->m_locPrev, Relative(parent->m_loc, loc));
        Unk_HkQsTransform start = {previous.m_pos.m, previous.m_rot.m, one};
        Unk_HkQsTransform end = {loc.m_pos.m, loc.m_rot.m, one};
        RECON_ASSERT(sub_0e214a0(&start), "startJoint.isOk()", JB_FILE, "InitRagdollPose", 0x7ec);
        RECON_ASSERT(sub_0e214a0(&end), "endJoint.isOk()", JB_FILE, "InitRagdollPose", 0x7ed);
        sub_0f6b4d0(entity, &start.m_translation);
        sub_0f6b500(entity, &start.m_rotation);
        RECON_ASSERT(invDt == invDt, "g_havok.m_invDt == g_havok.m_invDt", JB_FILE, "InitRagdollPose", 0x7f2);
        RECON_ASSERT(dt > 1.1920929e-7f, "g_havok.m_dt > HK_REAL_EPSILON", JB_FILE, "InitRagdollPose", 0x7f3);
        __m128 zero = _mm_setzero_ps();
        RagdollSetPoseAndVelocitiesSingleBody(entity, &start, &end, &zero, dt, rate, _mm_set1_ps(10000));
    }
}

static inline void MotionVector(Unk_HkRigidBody* entity, size_t slot, const __m128* vector)
{
    typedef void (*Apply)(void*, const __m128*);
    void* motion = &Field<uint8_t>(entity, 0x150);
    Field<Apply>(Field<void*>(motion, 0), slot)(motion, vector);
}

static inline void FlushImpulses(void* body)
{
    __m128 zero = _mm_setzero_ps();
    for (uint32_t i = 0; i < sub_08d2850(body); ++i) {
        const Unk_915Impulse& impulse = Impulse(body, i);
        if (_mm_movemask_ps(_mm_cmpeq_ps(impulse.linear, zero)) == 15 &&
            _mm_movemask_ps(_mm_cmpeq_ps(impulse.angular, zero)) == 15)
            continue;
        Unk_HkRigidBody* entity = Bodies(Ragdoll(body))[i];
        sub_0f69180(entity);
        const __m128* rotation = &g_16982c0.m_ws.m_qTrans.m_rotation;
        __m128 linear = impulse.linear;
        sub_0e24cf0(&linear, rotation, &linear);
        __m128 angular = impulse.angular;
        sub_0e24cf0(&angular, rotation, &angular);
        MotionVector(entity, 0xa8, &linear);
        MotionVector(entity, 0xb8, &angular);
    }
    memset(Field<void*>(body, 0x28), 0, size_t(sub_08d2850(body)) * sizeof(Unk_915Impulse));
}

static inline void AddPendingConstraints(void* body)
{
    uint8_t& complete = Field<uint8_t>(body, 0xb0);
    complete = 1;
    uint32_t count = Field<uint32_t>(Ragdoll(body), 0x28);
    for (uint32_t i = 0; i < count; ++i) {
        void* constraint = Constraints(Ragdoll(body))[i];
        if (!constraint || Field<void*>(constraint, 0x10))
            continue;
        void* a = Field<void*>(constraint, 0x28);
        void* b = Field<void*>(constraint, 0x30);
        if ((a && !Field<void*>(a, 0x10)) || (b && !Field<void*>(b, 0x10)))
            complete = 0;
        else
            sub_0f752f0(g_16982c0.m_pWorld, constraint);
    }
}

static inline void CorrectJoints(void* body)
{
    uint32_t count = sub_08d26c0(body);
    for (uint32_t i = 0; i < count; ++i) {
        Unk_JointedBodySkel* skel = Ragdoll(body);
        int32_t index = skel->field_30[i];
        if (index <= 0)
            continue;
        void* constraint = BodyConstraint(skel, index);
        if (!constraint)
            continue;
        int32_t parent = Field<int16_t*>(skel->field_40, 0x18)[i];
        if (parent < 0)
            continue;
        Unk_HkRigidBody* a = MappedBody(skel, parent);
        Unk_HkRigidBody* b = Bodies(skel)[index];
        if (!a || !b)
            continue;
        __m128 qa = Field<__m128>(a, 0x1e0), pa = a->field_1a0;
        __m128 qb = Field<__m128>(b, 0x1e0), pb = b->field_1a0;
        __m128 childPivot, parentPivot;
        if (sub_0fde9e0(constraint, &childPivot, &parentPivot))
            continue;
        __m128 delta = _mm_sub_ps(_mm_add_ps(UnkQ_Rotate(qa, parentPivot), pa),
                                  _mm_add_ps(UnkQ_Rotate(qb, childPivot), pb));
        if (Length3(delta)[0] > 1.0f) {
            __m128 pos = _mm_add_ps(delta, b->field_1a0);
            sub_0f6b4d0(b, &pos);
        }
        __m128 velocity = Field<__m128>(a, 0x230);
        if (LengthSquared(_mm_sub_ps(velocity, Field<__m128>(b, 0x230))) > 400.0f) {
            sub_0f69180(b);
            MotionVector(b, 0x88, &velocity);
        }
    }
}

// @func 0x008d77e0
void FrameSyncEnd(Unk_14e87b8* body)
{
    NdGameObject* owner = Owner(body);
    void* cache = sub_09f88d0(sub_07dcc00(owner));
    if (MotionType(body) == 6 || MotionType(body) == 7) {
        body->vf_98();
        if (!Field<uint8_t>(body, 0xba))
            sub_093db90(cache, Field<Unk_JointedBodySkelB*>(body, 0x10), Pose(body),
                        Field<void*>(body, 0x18), owner, Field<uint8_t>(body, 0xae));
        if (Field<uint32_t>(body, 0x80) == 2)
            MotionType(body) = 7;
        typedef void (*Physicalize)(void*, void*);
        Field<Physicalize>(Field<void*>(body, 0), 0x90)(body, cache);
    } else if (MotionType(body) == 2 || Field<uint8_t>(body, 0xad)) {
        sub_093db90(cache, Field<Unk_JointedBodySkelB*>(body, 0x10), Pose(body),
                    Field<void*>(body, 0x18), owner, Field<uint8_t>(body, 0xae));
        if (MotionType(body) == 2) {
            RECON_ASSERT(Ragdoll(body), "m_pRagdoll", JB_FILE, "FrameSyncEnd", 0x915);
            CopyToRagdollKeyframedOnly(Pose(body), Ragdoll(body));
        }
    }
    if (MotionType(body) == 2 || MotionType(body) == 3) {
        uint32_t data = Field<uint32_t>(Bodies(Ragdoll(body))[0], 0x18);
        RECON_ASSERT((data & 3) == 2, "data.m_type == RigidBodyUserData::kTypeJointedBody",
                     JB_FILE, "FrameSyncEnd", 0x91f);
        uint32_t index = Field<uint32_t>(Field<void*>(owner, 0x210), 0x30);
        if (Field<uint32_t>(body, 0xa4) != index || ((data >> 2) & 0x3ff) != index) {
            Field<uint32_t>(body, 0xa4) = index;
            SetBodyNames(body);
        }
        FlushImpulses(body);
        if (!Field<uint8_t>(body, 0xb0))
            AddPendingConstraints(body);
        if (Field<uint8_t>(body, 0xb2))
            CorrectJoints(body);
    }
    Field<uint8_t>(body, 0xa9) = Field<uint8_t>(body, 0xaa) = 0;
    if (Field<uint8_t>(body, 0xaf) && Ragdoll(body)) {
        for (uint32_t i = 0; i < sub_08d2850(body); ++i)
            sub_08e9800(Bodies(Ragdoll(body))[i], Field<uint32_t>(body, 0x84), false);
        Field<uint8_t>(body, 0xaf) = 0;
    }
    if (Field<float>(body, 0x78) > 0) {
        sub_08d80f0(body);
        Field<float>(body, 0x78) -= Field<float>(&g_16982c0, 0x5a0);
    }
    sub_08d2fa0(body);
}


static inline __m128 InverseSqrt915(__m128 d)
{
    __m128 r = _mm_rsqrt_ps(d);
    return _mm_andnot_ps(_mm_cmple_ps(d, _mm_setzero_ps()),
                         (r * _mm_set1_ps(0.5f)) * (_mm_set1_ps(3.f) - r * (d * r)));
}
static inline __m128 Normalize915(__m128 v)
{
    return v * InverseSqrt915(_mm_dp_ps(v, v, 0x7f));
}
static inline __m128 RotationBetween915(__m128 from, __m128 to)
{
    __m128 dot = _mm_dp_ps(from, to, 0x7f);
    if (!(dot[0] >= -0.99999f)) {
        __m128 q;
        sub_0e22980(&q, &from);
        return q;
    }
    __m128 half = g_1c06690[0x10];
    __m128 c = half + dot * half;
    __m128 inv = InverseSqrt915(c);
    __m128 axis = _mm_permute_ps(from, 0xc9) * _mm_permute_ps(to, 0xd2)
                - _mm_permute_ps(from, 0xd2) * _mm_permute_ps(to, 0xc9);
    __m128 scale = half * inv;
    if (dot[0] < -0.999f) {
        __m128 x = c - dot;
        scale = InverseSqrt915(_mm_dp_ps(axis, axis, 0x7f)) * (x * InverseSqrt915(x));
    }
    return _mm_blend_ps(axis * scale, c * inv, 8);
}

static inline void ComposeJoint915(Unk_JointParams& dst, const Unk_JointParams& parent,
                                  const Unk_JointParams& local)
{
    dst.m_scale = local.m_scale;
    dst.m_rot = UnkQ_Mul(parent.m_rot, local.m_rot);
    dst.m_trans = UnkQ_Rotate(parent.m_rot, local.m_trans) + parent.m_trans;
}

// @func 0x008d3220
void sub_08d3220(void* body, void* output)
{
    if (!MotionType(body) || MotionType(body) == 6 || MotionType(body) == 7)
        return;

    NdGameObject* owner = Owner(body);
    void* anim = sub_07dea90(owner);
    void* info = Field<void*>(anim, 0x98);
    if (!info)
        info = Field<void*>(anim, 0x18);
    const Unk_RsxSkel* skel = Field<Unk_RsxSkel*>(info, 0x28);
    const Unk_915Joint* hierarchy = JointTable(reinterpret_cast<const uint8_t*>(skel));
    const Unk_JointParams* defaults = sub_09bb0b0(skel);

    sub_08e4320();
    Locator world = owner->m_boundFrame.GetLocatorWs();
    const auto& qt = g_16982c0.m_ws.m_qTrans;
    __m128 neg;
    sub_0e24cf0(&neg, &qt.m_rotation, &qt.m_translation);
    __m128 inv = UnkQ_Conj(qt.m_rotation);
    __m128 one = g_1c06690[2];
    Unk_HkQsTransform frame = {
        RotateDirection(inv, world.m_pos.m, false) - neg, UnkQ_Mul(inv, world.m_rot.m),
        _mm_blend_ps(ReciprocalScale(one), _mm_setzero_ps(), 8) * one
    };
    sub_0e15a00(Ragdoll(body), Pose(body), &frame);
    sub_08e43c0();

    if (Field<uint8_t>(body, 0xb2)) {
        for (uint32_t i = 0; i < sub_08d26c0(body); ++i) {
            auto sk = Ragdoll(body);
            int index = sk->field_30[i];
            if (index <= 0)
                continue;
            void* constraint = BodyConstraint(sk, index);
            if (!constraint)
                continue;
            int parent = Field<int16_t*>(sk->field_40, 0x18)[i];
            if (parent < 0)
                continue;
            auto& a = Pose(body)[parent];
            auto& b = Pose(body)[i];
            __m128 childPivot, parentPivot;
            if (!sub_0fde9e0(constraint, &childPivot, &parentPivot))
                b.m_translation += (UnkQ_Rotate(a.m_rotation, parentPivot) + a.m_translation)
                                 - (UnkQ_Rotate(b.m_rotation, childPivot) + b.m_translation);
        }
    }

    if (Field<uint8_t>(body, 0xac)) {
        int32_t count = sub_08d26c0(body);
        auto skeleton = Field<Unk_JointedBodySkelB*>(body, 0x10);
        for (int32_t i = 0; i < count; ++i) {
            int parent = Field<int16_t*>(skeleton, 0x18)[i];
            if (parent == -1)
                continue;
            const auto& reference = Field<Unk_HkQsTransform*>(skeleton, 0x38)[i];
            auto& a = Pose(body)[parent];
            auto& b = Pose(body)[i];
            if (g_15208b0 && Field<int16_t*>(body, 0x90)[parent] >= 0) {
                __m128 offset;
                sub_0e24c70(&offset, &a.m_rotation, &reference.m_translation);
                __m128 q = RotationBetween915(Normalize915(offset),
                                              Normalize915(b.m_translation - a.m_translation));
                a.m_rotation = UnkQ_Mul(q, a.m_rotation);
            }
            sub_0e24c70(&b.m_translation, &a.m_rotation, &reference.m_translation);
            b.m_translation += a.m_translation;
        }
    }

    if (Field<uint8_t>(body, 0xb3) && !sub_08e1c40()) {
        auto composite = Field<Unk_955Owner*>(owner, 0x210);
        void* ragdoll = composite->bodies[0]->vf_28();
        if (RigidBody* parent = Field<RigidBodyHandle>(ragdoll, 0x258).ToBody()) {
            Locator w = owner->m_boundFrame.GetLocatorWs();
            Locator prev = Relative(w, parent->m_locPrev), current = Relative(w, parent->m_loc);
            for (uint32_t i = 0; i < sub_08d2850(body); ++i) {
                auto& jt = Pose(body)[i];
                Locator result = Compose(current, Relative(prev, Locator(jt.m_translation, jt.m_rotation)));
                jt.m_translation = result.m_pos.m;
                jt.m_rotation = result.m_rot.m;
            }
        }
    }

    auto self = static_cast<Unk_14e87b8*>(body);
    bool hasRagdoll = self->vf_28() != NULL;
    auto map = Field<Unk_915Mapper*>(body, 0x20);
    Unk_JointParams* out = Field<Unk_JointParams*>(output, 8);
    for (int i = 0; i < map->count; ++i) {
        const auto& entry = map->mappings[i];
        int j = entry.target;
        if (j == -1)
            continue;
        const auto& offset = Field<Unk_HkQsTransform>(&entry, 0x10);
        const auto& transform = Pose(body)[entry.source];
        out[j].m_scale = transform.m_scale * offset.m_scale;
        out[j].m_rot = UnkQ_Mul(transform.m_rotation, offset.m_rotation);
        out[j].m_trans = RotateDirection(transform.m_rotation, offset.m_translation, false)
                       + transform.m_translation;
        if (hasRagdoll) {
            int ancestor = j;
            for (int k = 0; k < 2 && ancestor > 0; ++k)
                ancestor = hierarchy[ancestor].parent;
            if (entry.source && ancestor > 0)
                continue;
            const auto* ref = reinterpret_cast<const Unk_JointParams*>(
                reinterpret_cast<const uint8_t*>(skel) + Field<uint32_t>(skel, 0x28));
            while (hierarchy[j].parent >= 0) {
                int p = hierarchy[j].parent;
                out[p].m_rot = UnkQ_Mul(out[j].m_rot, UnkQ_Conj(ref[j].m_rot));
                out[p].m_trans = out[j].m_trans - UnkQ_Rotate(out[p].m_rot, ref[j].m_trans);
                j = p;
            }
        }
    }

    auto rag = self->vf_28();
    const uint64_t* bits = NULL;
    const Unk_JointParams* source = Field<Unk_JointParams*>(anim, 0x30);
    if (rag && self->vf_d0()) {
        bits = Field<uint64_t*>(rag, 0x130);
        source = Field<Unk_JointParams*>(rag, 0x138);
    }
    for (int i = 0; i < map->chainCount; ++i) {
        const auto& chain = map->chains[i];
        Unk_915Temporary<int16_t> temp(chain.targetEnd - chain.targetStart + 1);
        Unk_915Path path = {temp.data, 0, temp.capacity};
        sub_08d15a0(hierarchy, chain.targetStart, chain.targetEnd, &path);
        temp.data = path.data;
        temp.capacity = path.capacity;
        temp.count = path.count;
        for (int k = 1; k < path.count - 1; ++k) {
            int j = path.data[k], p = hierarchy[j].parent;
            if (p < 0 || (!p && hasRagdoll))
                continue;
            bool enabled = !bits || (bits[uint32_t(j) >> 6] & (0x8000000000000000ull >> (j & 63)));
            __m128 t = _mm_set1_ps(enabled ? 0.05f : 1.0f);
            const auto& a = source[j];
            const auto& b = defaults[j];
            Unk_JointParams blended = {
                a.m_scale + t * (b.m_scale - a.m_scale),
                sub_0cd19b0(a.m_rot, b.m_rot, t).m,
                a.m_trans + t * (b.m_trans - a.m_trans)
            };
            ComposeJoint915(out[j], out[p], blended);
        }
    }
    if (!Field<uint8_t>(body, 0xa8)) {
        const auto& unmapped = Field<Unk_915Array<int16_t>>(map, 0x30);
        for (int i = 0; i < unmapped.count; ++i) {
            int j = unmapped.data[i], p = hierarchy[j].parent;
            if (p >= 0 && (p || !hasRagdoll))
                ComposeJoint915(out[j], out[p], defaults[j]);
        }
    }
    out[0].m_scale = _mm_set1_ps(Field<float>(body, 0x88));
}

// ---- opus-fin-1: inline destructors of the library class Unk_14e73d8 (vtable 0x14e73d8) ----
// Members are destroyed from the last array (+0x68) back to the string pointer at +0x10, which is a
// tail call into the library.  0x8db5a0 is the complete-object destructor slot, a jump to this body.
// @func 0x008db5f0
// @func 0x008db5a0 sym=_ZN11Unk_14e73d8D1Ev
// @func 0x008db5b0 sym=_ZN11Unk_14e73d8D0Ev
Unk_14e73d8::~Unk_14e73d8()
{
}
