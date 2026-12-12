// TU 959, 0x0938220..0x0939185, 15 functions. Reconstruction by phys8.
// No path string. Between havok-collision-cast.cpp and cloth.cpp in gamelib/ndphys.
// The attachment hook vtable 0x14e8738 is shared by the TU 813 derived class
// except for the destructors and slot +0x18. The latter forwards all five
// arguments before storing a second handle. State names from 0x14e8790.
#include <stdio.h>
#include "unk/game-object.h"
#include "unk/ndphys.h"
#include "unk/gamelib-script.h"
#include "unk/joint-modifiers.h" // sub_0a74fc0

typedef Unk_AttachHookBase Hook;
enum State959 { FreeFall, Fast, Slow, Stopped, StruckBg };

template<class T>
static inline T Read959(const void* p, size_t offset)
{
    T value;
    __builtin_memcpy(&value, (const U8*)p + offset, sizeof(value));
    return value;
}

static inline __m128 Up959() { return _mm_setr_ps(0, 1, 0, 0); }

static inline void SetBody959(Hook* hook, RigidBody* body)
{
    RigidBodyHandle h;
    sub_0a6dec0(&h, body);
    hook->field_20.m_id = h.m_id;
    hook->field_20.m_pBody = h.m_pBody;
}

static inline void Reset959(Hook* hook)
{
    _mm_storeu_ps(hook->field_10, _mm_setzero_ps());
    SetBody959(hook, NULL);
    hook->field_34 = -__FLT_MAX__;
    hook->field_50 = 1.0f;
    hook->field_38 = 0;
    _mm_storeu_ps(hook->field_40, Up959());
    hook->field_30 = FreeFall;
    hook->field_54 = hook->field_55 = false;
}

// @func 0x00938220 sym=_ZN18Unk_AttachHookBaseC1Ev
Unk_AttachHookBase::Unk_AttachHookBase() : field_38(0)
{
    Reset959(this);
}

// @func 0x009382b0
void sub_09382b0(Hook* hook)
{
    Reset959(hook);
}

// @func 0x00938320
void sub_0938320(Hook* hook, bool b)
{
    hook->field_54 = !b;
}

// @func 0x00938330
void sub_0938330(Hook* hook, bool b)
{
    hook->field_55 = !b;
}

static inline void Bind959(Hook* hook, RigidBody* body)
{
    SetBody959(hook, body);
    _mm_storeu_ps(hook->field_10, body ? sub_0a6c600(body).m : _mm_setzero_ps());
}

// @func 0x00938340
void sub_0938340(Hook* hook, RigidBody* body)
{
    Bind959(hook, body);
}

// @func 0x009383a0
RigidBody* sub_09383a0(const Hook* hook)
{
    return hook->field_20.ToBody();
}

static inline Process* Owner959(const void* body)
{
    const Unk_RigidBodyData* rec = static_cast<const Unk_RigidBodyData*>(body);
    return Unk_ProcessFromHandle(rec->field_88, rec->field_90);
}

static inline RigidBody* Body959(Unk_HkRigidBody* entity)
{
    return (Read959<U64>(entity, 0x18) & 3) == 1 ? sub_0904fa0(entity) : NULL;
}

static inline bool AcceptNormal959(__m128 normal)
{
    __m128 dot = _mm_and_ps(UnkV_Dot3(normal, Up959()), _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff)));
    return _mm_movemask_ps(_mm_cmplt_ps(_mm_set1_ps(g_15209f8), dot)) != 0;
}

// @func 0x009383b0
bool sub_09383b0(Hook* hook, Unk_HkRigidBody* entity, const Unk_Vec4* contact, U64* outObject,
                 RigidBody** outBody, Unk_Vec4* point, Unk_Vec4* normal, bool update)
{
    *outObject = 0;
    *outBody = NULL;
    RigidBody* body = Body959(entity);
    NdGameObject* owner = body ? static_cast<NdGameObject*>(Owner959(body)) : NULL;
    if (!owner) {
        if (update) {
            SetBody959(hook, NULL);
            hook->field_30 = StruckBg;
        }
        return false;
    }
    U64 object = owner->vf_438();
    if (!object || sub_0bebb00(owner->field_38, 0x32f2d823))
        return false;
    __m128 n = contact[1].m;
    if (!AcceptNormal959(n))
        return false;
    *outObject = object;
    *point = contact[0];
    normal->m = n;
    if (update && hook->field_30 != StruckBg) {
        if (sub_0bebb00(owner->field_38, 0x775bef07) && owner->vf_260() == 0x76a42b46)
            *outBody = sub_07e49a0(owner);
        else
            *outBody = body;
    }
    return true;
}

static inline void Stamp959(Hook* hook)
{
    hook->field_34 = float(sub_0a74fc0()->m_frame) / 300.0f;
    if (hook->field_30 == Slow)
        hook->field_30 = Fast;
}

static inline __m128 Flip959(__m128 n)
{
    return _mm_xor_ps(n, _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0.0f));
}

// @func 0x009385d0
void Unk_AttachHookBase::vf_18(void* rec, void*, void* other, const Unk_ContactCallbackInfo& info)
{
    if (!Owner959(rec) || !other || field_30 == Stopped || field_30 == StruckBg)
        return;
    const auto* event = static_cast<const Unk_HkContactPointEvent*>(info.m_pEvent);
    const auto* src = static_cast<const Unk_Vec4*>(event->m_pContactPoint);
    Unk_Vec4 contact[2] = {src[0], src[1]};
    if (info.m_isB) {
        const __m128 n = contact[1].m;
        contact[0].m = _mm_add_ps(contact[0].m, _mm_mul_ps(n, UnkV_Splat3(n)));
        contact[1].m = Flip959(n);
    }
    U64 object = 0;
    RigidBody* body = NULL;
    Unk_Vec4 point, normal;
    if (!sub_09383b0(this, static_cast<Unk_HkRigidBody*>(other), contact, &object, &body, &point, &normal, true))
        return;
    Stamp959(this);
    if (!Read959<U32>(info.m_pEvent, 0x10)) {
        U16 index = Read959<U16>(info.m_pEvent, 0x58);
        if (index < 64)
            field_38 |= U64(1) << index;
    }
    if (field_20.ToBody() != body)
        Bind959(this, body);
}

// @func 0x009387b0
void sub_09387b0(Hook* hook)
{
    Stamp959(hook);
}

// INFERRED: the event at +0x18 references a list of 0x30-byte contacts
// beginning at +0x10. The end pointer is reloaded after each iteration.
static inline const U8* ContactList959(const Unk_ContactCallbackInfo& info)
{
    return Read959<const U8*>(info.m_pEvent, 0x18);
}

static inline U32 Count959(const U8* list)
{
    return U32((Read959<const U8*>(list, 0) - (list + 0x10)) / 0x30);
}

// @func 0x009387f0
void Unk_AttachHookBase::vf_20(void* rec, void*, void* other, const Unk_ContactCallbackInfo& info)
{
    if (!Owner959(rec) || !other || field_30 == Stopped || field_30 == StruckBg)
        return;
    U64 mask = 0;
    __m128 count = _mm_setzero_ps();
    __m128 sum = _mm_setzero_ps();
    for (U32 i = 0; i < Count959(ContactList959(info)); ++i) {
        __m128 normal = Read959<__m128>(ContactList959(info), 0x20 + i * 0x30);
        if (info.m_isB)
            normal = Flip959(normal);
        RigidBody* body = Body959(static_cast<Unk_HkRigidBody*>(other));
        NdGameObject* owner = body ? static_cast<NdGameObject*>(Owner959(body)) : NULL;
        if (!owner || !owner->vf_438() || sub_0bebb00(owner->field_38, 0x32f2d823) || !AcceptNormal959(normal))
            continue;
        U16 index = Read959<U16>(ContactList959(info), 0x30 + i * 0x30);
        if (index < 64)
            mask |= U64(1) << index;
        count = _mm_add_ps(count, _mm_set1_ps(1));
        sum = _mm_add_ps(sum, normal);
        if (g_16d9030 && !g_16d902f) {
            char buffer[128];
            sprintf(buffer, "%u", unsigned(index));
        }
    }
    if (field_38 != mask) {
        field_38 = mask;
        Stamp959(this);
    }
    __m128 inv = _mm_and_ps(UnkV_RecipNR(count), _mm_cmplt_ps(_mm_setzero_ps(), count));
    __m128 avg = _mm_mul_ps(inv, sum);
    _mm_storeu_ps(field_40, UnkV_NormalizeOr(avg, UnkV_Dot3(avg, avg), Up959()));
}

// @func 0x00938c00
void Unk_AttachHookBase::vf_28(void* rec, void*, void* other, const Unk_PairRemovedInfo& info)
{
    if (!Owner959(rec) || !other || field_30 == Stopped || field_30 == StruckBg)
        return;
    U16 index = Read959<U16>(info.m_pEvent, 0);
    if (index < 64 && (field_38 & (U64(1) << index))) {
        field_38 &= ~(U64(1) << index);
        Stamp959(this);
    }
    if (g_16d9030 && !g_16d902f)
        if (Process* owner = Owner959(rec))
            owner->vf_30();
}

// @func 0x00938dd0
void sub_0938dd0(Hook* hook, NdGameObject* owner)
{
    if (hook->field_54 || hook->field_30 == StruckBg)
        return;
    hook->field_30 = Stopped;
    RigidBody* body = hook->field_20.ToBody();
    if (!body)
        return;
    owner->vf_1a8(reinterpret_cast<U64>(body));
    owner->vf_390(2);
    if (hook->field_55)
        return;
    void* level;
    if (RigidBody* attached = sub_0a6c290(body)) {
        Process* process = Owner959(attached);
        if (!process)
            return;
        level = process->m_pLevel;
        if (!level || Read959<U16>(level, 0) == 2)
            return;
    } else {
        // Original 0x938edc passes NULL, although 0x907690 reads [rdi+0xe0].
        // UNRESOLVED: whether this branch can ever be reached.
        level = sub_0907690(NULL);
        if (!level)
            return;
    }
    sub_0a7f3f0(owner, level);
}

// @func 0x00938f10
void sub_0938f10(Hook* hook, Process* process)
{
    NdGameObject* owner = static_cast<NdGameObject*>(process);
    if (!g_16d902f) {
        U32 count = __builtin_popcountll(hook->field_38);
        switch (hook->field_30) {
        case FreeFall:
            if (count) {
                hook->field_30 = Fast;
                hook->field_50 = 1.0f;
            }
            break;
        case Fast: {
            Clock* clock = sub_0a74fc0();
            if (count && float(clock->m_frame) / 300.0f - hook->field_34 >= 0.5f) {
                hook->field_30 = Slow;
                hook->field_50 = 20.0f;
            }
            break;
        }
        case Slow: {
            Clock* clock = sub_0a74fc0();
            if (count && float(clock->m_frame) / 300.0f - hook->field_34 >= 1.0f)
                sub_0938dd0(hook, owner);
            break;
        }
        case StruckBg:
            hook->field_50 = 1.0f;
            break;
        }
        if (g_16d9030) {
            char buffer[128];
            sprintf(buffer, "%s (c=%u)", hook->field_30 < 5 ? g_14e8790[hook->field_30] : "unknown", count);
            owner->m_boundFrame.GetLocatorWs();
            owner->m_boundFrame.GetLocatorWs();
        }
    }

    RigidBody* body = reinterpret_cast<RigidBody*>(sub_07e51a0(owner));
    if (!body)
        return;
    sub_0909890(body, hook->field_20.ToBody());
    sub_0909570(body, hook->field_50, Read959<float>(body, 0xa8));
    if (!hook->field_20.ToBody())
        return;
    if (!g_16982c0.m_ws.field_81) {
        Unk_Vec4 velocity = sub_0909b20(body);
        velocity.m = _mm_sub_ps(velocity.m, _mm_loadu_ps(hook->field_10));
        velocity.m = _mm_add_ps(velocity.m, sub_0a6c600(hook->field_20.ToBody()).m);
        Unk_Vec4 angular = sub_0909ab0(body);
        sub_0909b90(body, &velocity, &angular);
    }
    _mm_storeu_ps(hook->field_10, sub_0a6c600(hook->field_20.ToBody()).m);
}

// @func 0x00939170 sym=_ZN18Unk_AttachHookBaseD2Ev
// @func 0x00939180 sym=_ZN18Unk_AttachHookBaseD0Ev
// Complete and deleting destructors. Clang emits D2 for the empty complete destructor in this vtable.
