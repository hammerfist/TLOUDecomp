// TU 511, 0x4e96b0..0x4ea036, 9 functions. No source path string.
// After nearby-object-searcher.cpp. Player::DebugFly [N] at 0x10e44e0.
#include "unk/player-debug-fly.h"
#include "unk/corelib-memory.h"
#include "unk/startup.h"
#include "unk/ndlib-io.h"
#include <math.h>

namespace {
template<class T> T& field(void* p, size_t offset)
{
    return *(T*)((U8*)p + offset);
}
template<class... A> void invoke(void* p, size_t offset, A... args)
{
    ((void(*)(void*, A...))(*(void***)p)[offset / 8])(p, args...);
}
U32 now511() { return field<U32>(sub_0a74fc0(), 0x10); }
void message511(Process* p, U32 msg)
{
    // The target's handle is read before the arguments are cleared [V 0x4e9a3e].  Q14: locals.
    auto* pHandle = p->m_pHandle;
    U32 id = p->field_8c;
    // Four separate empty arguments (8-byte aligned, not one 16-aligned array) [V 0x4e9a49].
    Unk_BoxedValue a0, a1, a2, a3, result;
    a0.m_type = 0;
    a0.m_value = 0;
    a1.m_type = 0;
    a1.m_value = 0;
    a2.m_type = 0;
    a2.m_value = 0;
    a3.m_type = 0;
    a3.m_value = 0;
    sub_0a71ca0(&result, NULL, 0, msg, pHandle, id, &a0, &a1, &a2, &a3);
}
__m128 forward511(__m128 v)
{
    float x = v[0], y = v[1], z = v[2], w = v[3];
    float yz = y*z - w*x;
    __m128 axis = _mm_setr_ps(x*z + w*y, yz, -(x*x + y*y), yz);
    return _mm_add_ps(_mm_add_ps(axis, axis), _mm_setr_ps(0, 0, 1, 0));
}
float speed511(float input, I32 elapsed)
{
    float t = (elapsed / 300.0f - 1) * 0.25f;
    t = t > 0 ? t : 0;
    t = t < 1 ? t : 1;
    return (t * 10 + (1 - t)) * (input * 6 + (1 - input) * 0);
}
}

struct Unk_DebugFly : Unk_PlayerStateBase
{
    ~Unk_DebugFly() override;
    void OnEvent(Unk_Event*) override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    U32 start;
    float lastOffset;
    Unk_PlayerJoypad* pad() { return &field<Unk_PlayerJoypad>(m_pOwner, 0x1cb0); }
};
static_assert(sizeof(Unk_DebugFly) == 0x20, "state size");

// @func 0x004e96b0
Unk_ProcessStateObj* sub_04e96b0(const Unk_StateRecord* record, void*)
{
    auto* state = new Unk_DebugFly;
    state->start = 0;
    state->m_pRecord = record;
    return state;
}

// @func 0x004e96f0
bool sub_04e96f0(Process* p) { return sub_0a802a0(p, &g_15eec48); }

// @func 0x004e9700 sym=_ZN12Unk_DebugFlyD1Ev
// @func 0x004e9710 sym=_ZN12Unk_DebugFlyD0Ev
Unk_DebugFly::~Unk_DebugFly() {}

// @func 0x004e9730
void Unk_DebugFly::OnEvent(Unk_Event* event)
{
    if (event->m_message != 0x539335e)
        Unk_PlayerStateBase::OnEvent(event);
}

// @func 0x004e9740
void Unk_DebugFly::Enter()
{
    auto* p = (Character*)m_pOwner;
    invoke(field<void*>(p, 0x1190), 0x48);
    U32 empty = 0;   // a 32-bit zero [V 0x4e9784]
    invoke(field<void*>(p, 0x1170), 0xc8, &empty);
    SetVelocity(&field<Unk_NdPlayerCollision>(p, 0x1e30), _mm_setzero_ps());
    start = now511();
    invoke(field<void*>(p, 0x1078), 0x38);
    if (void* obj = field<void*>(p, 0x1088))
        invoke(obj, 0x388, -1.0f);
    for (int i = 0; i < 4; ++i)
        sub_049dc80(p)->ClearAllActions(i);
    void* memory = sub_049dc80(p)->AllocAction();
    I32 size = field<I32>(sub_049dc80(p), 0x128);
    alignas(16) U8 storage[0x110];
    auto* stack = (Unk_Allocator*)storage;
    sub_0c7e9d0(stack, NULL);
    sub_0c7ec20(stack, memory, size);
    PushAllocator(stack, "", 0, "");
    auto* seq = sub_049dc80(p);
    void* mem = operator new(sizeof(Unk_14b9260));
    void* update = operator new(0x90);
    sub_0498530(update, 0x1760bbfe, 0.2f, 0.2f, NULL, 2);
    auto* action = new (mem) Unk_14b9260(NULL);
    action->m_pUpdate = update;
    action->ValidatePointers();
    seq->sub_07f3ef0(0, action);
    PopAllocator();
    sub_0c7ea10(stack);
    invoke(field<void*>(m_pOwner, 0x10b0), 0x98, 0.2f);
    lastOffset = 0;
    message511(p, 0x3a7f24da);
}

// @func 0x004e9a10
void Unk_DebugFly::Exit()
{
    auto* p = m_pOwner;
    field<U32>(p, 0x1460) = field<U32>(field<void*>(p, 0xb0), 0x10);
    sub_07be5c0(pad(), 0xe92e6b62);
    message511(p, 0x05c54076);
}

// @func 0x004e9ad0
void Unk_DebugFly::Update()
{
    auto* p = (Character*)m_pOwner;
    float y = p->m_boundFrame.GetLocatorWs().m_pos.m[1];
    field<float>(m_pOwner, 0x1070) = y;
    invoke(field<void*>(p, 0x1078), 0x38);
    struct FlyCamera : Unk_CameraStartInfo { float blend; } info;
    static_assert(__builtin_offsetof(FlyCamera, blend) == 0x54, "blend offset");
    info.blend = 0.5f;
    void* camera = &g_158a5a0;
    U64 params = 0;
    sub_028c780(field<U32>(p, 0x27d4), &camera, 0, &params, &info);
    if (!g_15dee08[0x32])
        sub_0a7a870(&g_1769bb0, 0x5db3d1a5);
    if (!sub_07bd8a0() && sub_07be4e0(&field<Unk_PlayerJoypad>(p, 0x1cb0), 0xe92e6b62, true)) {
        SetVelocity(&field<Unk_NdPlayerCollision>(p, 0x1e30), _mm_setzero_ps());
        invoke(p, 0xa60);
    }
    if (sub_07be490(pad(), 0) < 0.7f)
        start = now511();
    Unk_Vec4 stick = sub_07be3d0(pad(), 0);
    float input = sub_07be490(pad(), 0);
    float speed = speed511(input, I32(now511() - start));
    __m128 v = _mm_mul_ps(stick.m, _mm_set1_ps(speed));
    v[1] = sub_07be4e0(pad(), 0x31f12b93, true) ? 2.5f :
        sub_07be4e0(pad(), 0xaf6c0900, true) ? -2.5f : 0.0f;
    p->sub_07cde70(_mm_mul_ps(_mm_add_ps(v,v), _mm_set1_ps(GetProcessDeltaTime())));
    float time = I32(now511()) / 300.0f;
    float offset = sinf(time + time) * 0.075f;
    float change = offset - lastOffset;
    lastOffset = offset;
    p->sub_07cde70(_mm_setr_ps(0, change, 0, 0));
    field<Unk_Vec4>(p, 0x1ee0) = _mm_setzero_ps();
    __m128 view = forward511(sub_074a020(field<I32>(p, 0x27d4)).m_rot.m);
    view[1] = 0;
    __m128 fallback = forward511(p->m_boundFrame.GetLocatorWs().m_rot.m);
    __m128 dir = UnkV_NormalizeOr(view, UnkV_Dot3(view, view), fallback);
    p->sub_07cded0(sub_0c6e230(dir, _mm_setr_ps(0, 1, 0, 0), true));
    sub_054ca70(this);
}

Unk_StateRecord g_15eec48;
// @func 0x004e9ff0 sym=_GLOBAL__sub_I_tu_0511.cpp
static struct Init511 {
    Init511()
    {
        sub_001b9a0(&g_15eec48, "Player", "DebugFly", sub_04e96b0,
                    StringToStringId("DebugFly", true), 6);
    }
} s_init511;
