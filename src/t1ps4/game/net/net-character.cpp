// t1ps4/src/game/net/net-character.cpp (TU 408, 0x003a8130..0x003afc91, 145 functions)
// Reconstructed by net3. Original path from the assert string at 0x10d0b45.
// Evidence from the CUSA00552 text. [V] offsets and dispatch slots from
// disassembly, [N] type/state names from registration, [I] field and ABI types.
// The shared NetCharacter view omits most of the PlayerBase and derived storage.
// 0x3af900 registers the snapshot, six state factories and NetCharacter.
// The constructor at 0x3af610 builds six 0x1d20 snapshot records at +0x1110.
// The eight process handles at +0xc300 are refreshed from the replicated
// inventory at 0x3abd70. The action handle is separate at +0xc380.
// UNRESOLVED: exact names of dispatch slots and helper parameters, layouts of
// the two temporary spawn buffers and external definitions of the raw vtables.
#include "unk/net-character.h"

namespace
{
template<class T> T& field(void* p, ptrdiff_t offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}

template<class R, class... A> R dispatch(void* p, unsigned slot, A... args)
{
    return field<R (*)(void*, A...)>(field<void*>(p, 0), slot)(p, args...);
}

Process* resolve(void* p, ptrdiff_t offset)
{
    return Unk_ProcessFromHandle(field<Unk_ProcessHandle>(p, offset));
}
}

static const char kSource[] = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-character.cpp";

static void updateMagnet(Process* owner)
{
    if (sub_0418770(g_15dee08))
    {
        auto* magnet = &field<Unk_05afd30>(owner, 0xc7a0);
        sub_05b0310(magnet, owner);
        sub_05afe30(magnet, owner);
    }
}

static void sendMoveEvent(Process* target, U32 message, Unk_BoxedValue first, Unk_BoxedValue second)
{
    Unk_BoxedValue result, third = {}, fourth = {};
    auto* rec = target ? field<Unk_ProcessHandleRec*>(target, 0x78) : nullptr;
    U32 id = target ? field<U32>(target, 0x8c) : 0;
    sub_0a71ca0(&result, nullptr, 0, message, rec, id, &first, &second, &third, &fourth);
}

static __m128 rotatePoint(__m128 v, __m128 q, bool inverse)
{
    __m128 a = v * _mm_permute_ps(q, 9);
    __m128 b = q * _mm_permute_ps(v, 9);
    __m128 cross = inverse ? a - b : b - a;
    __m128 next = _mm_permute_ps(cross, 9);
    __m128 t = _mm_permute_ps(q * cross, 9);
    __m128 u = q * _mm_permute_ps(next, 9);
    __m128 correction = UnkV_Splat3(q) * next + _mm_permute_ps(inverse ? t - u : u - t, 9);
    return v + (correction + correction);
}

static void adjustPosition(Character* p, BoundFrame& frame, Locator& loc)
{
    __m128 delta = loc.m_pos.m - frame.GetLocatorWs().m_pos.m;
    auto* parent = frame.GetParentSpace();
    __m128 start = rotatePoint(frame.GetLocatorWs().m_pos.m - parent->m_pos.m, parent->m_rot.m, true);
    parent = frame.GetParentSpace();
    __m128 goal = rotatePoint((delta + frame.GetLocatorWs().m_pos.m) - parent->m_pos.m,
                              parent->m_rot.m, true);
    Unk_Vec4 adjusted(goal), up(_mm_setr_ps(0, 1, 0, 0));
    U64 hit = 0;
    float speed = 0;
    sub_07c0960(p, &adjusted, &up, &hit, &speed);
    __m128 diff = _mm_blend_ps(goal, adjusted.m, 2) - start;
    __m128 norm = UnkV_Dot3(diff, diff);
    __m128 distance = UnkV_SafeSqrt(norm);
    __m128 motion = UnkV_SafeSqrt(UnkV_Dot3(delta, delta));
    __m128 step = _mm_min_ps(distance, _mm_max_ps(motion, _mm_set1_ps(GetProcessDeltaTime() * speed)));
    __m128 pos = start + step * UnkV_NormalizeOr(diff, norm, _mm_setzero_ps());
    parent = frame.GetParentSpace();
    loc.m_pos.m = rotatePoint(pos, parent->m_rot.m, false) + parent->m_pos.m;
}

static void assignHandle(Unk_ProcessHandle& h, Process* process)
{
    h.m_pRec = process ? field<Unk_ProcessHandleRec*>(process, 0x78) : nullptr;
    h.m_id = process ? field<U32>(process, 0x8c) : 0;
}

static void syncSpawnedObject(NetCharacter* p, void* data, bool positioned)
{
    int offset = positioned ? 0xc2f0 : 0xc2e0;
    auto& h = field<Unk_ProcessHandle>(p, offset);
    auto* current = (NdLocatableObject*)resolve(p, offset);
    auto& id = field<U32>(data, positioned ? 0x58 : 0x54);
    if (current)
    {
        if (id && dispatch<U32>(current, 0x190) == id)
        {
            if (positioned)
                current->sub_07cdd90(field<Locator>(data, 0x60));
            return;
        }
        bool removed = !id;
        sub_0a7f5b0(current);
        assignHandle(h, nullptr);
        if (removed)
            return;
    }
    else if (!id)
        return;

    auto* spawner = sub_07a0730((Unk_LevelMgr*)g_1524a70.field_48, id);
    if (!spawner)
        return;
    Unk_SpawnInfo_14ed1f0 info(positioned ? 0x683456b5 : 0x310f465e, g_1769bb0.field_f8);
    field<EntitySpawner*>(&info, 0x58) = spawner;
    info.field_3c = 1;
    Locator pose;
    if (positioned)
        field<Locator*>(&info, 0x20) = &field<Locator>(data, 0x60);
    else
    {
        pose = field<BoundFrame>(p, 0xd0).GetLocatorWs();
        field<Locator*>(&info, 0x20) = &pose;
    }
    if (auto* object = sub_0a80bb0(&info, nullptr))
    {
        if (!positioned)
            sendMoveEvent(object, 0x42aba5e0, {field<U32>(p, 0x1024), 0, 2}, {});
        assignHandle(h, object);
    }
}

// @func 0x003a8130
void* sub_03a8130(void*, void* mem)
{
    return mem ? mem : ::operator new(0x50);
}

// @func 0x003a8150
void* sub_03a8150(void*, void* mem)
{
    return mem ? mem : ::operator new(0x70);
}

// @func 0x003a8170
void* sub_03a8170(void*, void* mem)
{
    return mem ? mem : ::operator new(0x110);
}

// @func 0x003a8190
void* sub_03a8190(void*, void* mem)
{
    return mem ? mem : ::operator new(0x10);
}

// @func 0x003a81b0
void sub_03a81b0(NetCharacter* p)
{
    field<void**>(p, 0) = vt_14b04a8 + 2;
    sub_03a8300(p);
    // The animation pointer is checked twice in the original teardown.
    const int owned[] = {0xc3b0, 0xc3b8, 0xc3c0, 0xc3c8, 0xc3b8, 0xc3d0};
    for (int offset : owned)
    {
        void*& object = field<void*>(p, offset);
        if (object)
        {
            dispatch<void>(object, 8);
            object = nullptr;
        }
    }
    auto*& modifiers = field<Unk_JointModifiers*>(p, 0xc790);
    if (modifiers)
    {
        sub_0a0d040(modifiers);
        if (modifiers)
            ::operator delete(modifiers);
        modifiers = nullptr;
    }
    field<NdInteractControl>(p, 0xcb70).NdInteractControl::~NdInteractControl();
    field<U32>(p, 0xc9b8) = 0;
    field<U32>(p, 0xc8a0) = 0;
    sub_0927c10(&field<Unk_CastJob>(p, 0xc690));
    sub_0927c10(&field<Unk_CastJob>(p, 0xc5b0));
    sub_0927c10(&field<Unk_CastJob>(p, 0xc4d0));
    sub_0468de0(p);
}

// @func 0x003a8300
void sub_03a8300(Character* p)
{
    for (int i = 0; i < 8; ++i)
        sub_0a7f5b0(resolve(p, 0xc300 + i * 16));
    sub_0a7f5b0(resolve(p, 0xc2e0));
    sub_0a7f5b0(resolve(p, 0xc390));
    WeaponSetWeaponOverlayBase(p, nullptr);
}

// @func 0x003a84e0
void sub_03a84e0(NetCharacter* p)
{
    sub_03a81b0(p);
    ::operator delete(p);
}

// @func 0x003a8500
void* sub_03a8500(Process* p)
{
    auto* m = sub_0a0d160(dispatch<Unk_JointModifiers*>(p, 0x308), 1);
    return m ? dispatch<void*>(m, 0x68) : nullptr;
}

// @func 0x003a8530
const void* sub_03a8530(Process* p)
{
    auto* m = dispatch<const Unk_JointModifiers*>(p, 0x310)->GetModifier(1);
    return m ? dispatch<const void*>(const_cast<Unk_JointModifier*>(m), 0x70) : nullptr;
}

// @func 0x003a8560
void* sub_03a8560(void* owner, void* mem)
{
    void* snapshot = mem ? mem : ::operator new(0x170);
    new (snapshot) ProcessSnapshot((Process*)owner, StringToStringId("NetCharacterSnapshot", true));
    field<void**>(snapshot, 0) = vt_1480540 + 2;
    sub_0a7b8e0(&field<BoundFrame>(snapshot, 0x60));
    field<U64>(snapshot, 0xc0) = 0;
    field<U32>(snapshot, 0xc8) = 0;
    field<U32>(snapshot, 0x104) = 0;
    field<U64>(snapshot, 0x108) = 0;
    field<U64>(snapshot, 0x118) = 0;
    __builtin_memset(&field<U8>(snapshot, 0xd0), 0, 16);
    field<U32>(snapshot, 0xe0) = 0;
    __builtin_memset(&field<U8>(snapshot, 0xf0), 0, 16);
    field<U8>(snapshot, 0x100) = 0;
    field<U32>(snapshot, 0x12c) = 0;
    field<U32>(snapshot, 0x154) = 0;
    field<void**>(snapshot, 0) = vt_14b0f28 + 2;
    field<U64>(snapshot, 0x160) = 0;
    field<U32>(snapshot, 0x168) = 0;
    return snapshot;
}

// @func 0x003a8650
void* sub_03a8650(void* p)
{
    return sub_0bebbc0(&g_15c21e8, p, nullptr);
}

// @func 0x003a8670
Unk_TypeRecord* sub_03a8670()
{
    return &g_15c21e8;
}

// @func 0x003a8680
void* sub_03a8680(void* p)
{
    return p && Unk_TypeRecordIsA(field<void*>(p, 8), &g_15c21e8) ? p : nullptr;
}

// @func 0x003a86c0
const void* sub_03a86c0(void* p)
{
    return p && Unk_TypeRecordIsA(field<void*>(p, 8), &g_15c21e8) ? p : nullptr;
}

// @func 0x003a8700
void sub_03a8700(Character* p, ProcessSnapshot* snapshot)
{
    RECON_ASSERT(snapshot, "pSnapshot", kSource, "RefreshSnapshot", 181);
    void* net = sub_03a8680(snapshot);
    field<U32>(net, 0x158) = field<U32>(p, 0x1024);
    auto h = dispatch<Unk_ProcessHandle>(p, 0x800);
    field<Unk_ProcessHandleRec*>(net, 0x160) = h.m_pRec;
    field<U32>(net, 0x168) = h.m_id;
    p->Character::RefreshSnapshot(snapshot);
}

// @func 0x003a87c0
void* sub_03a87c0(void* p)
{
    return sub_0bebbc0(&g_15c21e8, p, nullptr);
}

// @func 0x003a87e0
I32 sub_03a87e0(PlayerBase* p, Unk_SpawnInfo_14ed1f0* info)
{
    field<U32>(p, 0xc2d0) = field<U32>(p, 0xc2d4) = field<U32>(p, 0xc2cc) = 0xc0000000;
    field<void*>(p, 0xc790) = nullptr;
    field<U32>(p, 0xc3a8) = field<U32>(p, 0xc3a4) = field<U32>(p, 0xc440) = 0;
    field<U8>(p, 0xc231) = field<U8>(p, 0xc230) = 0;
    auto& flags = field<U16>(p, 0xcc10);
    flags = (flags & 0xf880) | 12;
    field<float>(p, 0x101c) = 0;
    __builtin_memset(&field<U8>(p, 0xc3b0), 0, 0x30);
    field<U32>(p, 0xc3ac) = info->sub_0a6ecc0(0);
    field<U8>(p, 0xc2c0) = 0;
    sub_0c6f8e0(field<U32>(p, 0x1024));
    if (void* data = field<void*>(info, 0x28))
    {
        field<U32>(p, 0x1024) = field<U32>(data, 0x34);
        field<U32>(p, 0x1028) = field<U32>(data, 0x38);
    }
    I32 result = p->PlayerBase::vf_60(info);
    if (result > 0)
        return result;
    auto& playerFlags = field<U8>(p, 0x5f0);
    RECON_ASSERT(!(playerFlags & 2), "!m_isMenuPlayer", kSource, "Init", 249);
    for (U32 i = 0; i < field<U32>(sub_07e0050(p), 0x20); ++i)
        sub_0ad0930(sub_07e0050(p), 0x80000);
    if (!field<void*>(info, 0x28))
        playerFlags &= ~1;
    if (!(playerFlags & 2))
    {
        alignas(16) U8 snapshot[0xb1d0];
        sub_0095410(snapshot, info->vf_00("unknown"), 0, 0xc45cf708, 0, 0x791ee809, p, 500);
        sub_03a8f10(&field<U8>(p, 0x1030), snapshot);
        sub_07e0830(p, 3);
    }
    field<U8>(p, 0x42) &= ~2;
    dispatch<void>(p, 0x3b8, sub_0062a50());
    sub_03a92d0(p);
    if (!(playerFlags & 2))
    {
        if (void* blocker = sub_08879e0(&g_167b450, p, 1, 0))
        {
            field<U8>(blocker, 0x20) = sub_0062a50();
            field<U32>(blocker, 0x18) = field<U32>(p, 0x8c);
            field<U8>(blocker, 0x25) &= ~1;
            SetNavBlocker(p, blocker);
        }
        dispatch<void>(p, 0x930);
    }
    sub_07e27c0(p, true);
    if (sub_03eb200(g_15d5d40))
    {
        auto* region = (Unk_07fde00*)::operator new(0x40);
        sub_07fde00(region, dispatch<U32>(p, 0x460), true);
        sub_07dea80(p, region);
    }
    sub_04d4ed0(&field<U8>(p, 0xc240));
    auto init = [p](unsigned offset, void* object, unsigned slot) {
        field<void*>(p, offset) = object;
        dispatch<void>(object, slot, p);
    };
    init(0xc3b0, sub_0394530(), 0x10);
    field<SsAnimate*>(p, 0xc3b8) = sub_0411f50(p);
    init(0xc3c8, sub_0411cd0(), 0x178);
    if (U32 id = field<U32>(p, 0x728))
        dispatch<void>(field<void*>(p, 0xc3c8), 0x40, id);
    init(0xc3d0, sub_038b010(), 0x10);
    init(0xc3c0, sub_0402520(), 0x10);
    init(0xc3d8, sub_04058c0(), 0x10);
    sub_07c2580(45, 60, p);
    flags &= ~1;

    auto* tracker = sub_03f1850(g_15d5d40, field<U32>(p, 0x1024));
    void* service = tracker ? field<void*>(p, 0x3e8) : nullptr;
    auto* config = tracker ? (U8*)LookupPointer(sub_0389890(tracker)) : nullptr;
    if (service && config)
    {
        alignas(16) U8 params[0x50] = {};
        U32 id = field<U32>(config, 0);
        field<U32>(params, 8) = 1;
        field<U32>(params, 12) = field<U32>(params, 20) = id;
        auto& handle = field<Unk_ProcessHandleRec*>(p, 0x78);
        auto& pid = field<U32>(p, 0x8c);
        field<I32>(params, 0x18) = g_151dbf8.sub_038d710(0x98b1c268, {handle, pid}, 0, nullptr);
        field<U32>(params, 0x1c) = field<U32>(config, 0x10);
        field<U32>(params, 0x20) = field<U32>(config, 0xc);
        field<U32>(params, 4) = id;
        field<float>(params, 0x30) = float(field<I32>(config, 0x3c));
        field<float>(params, 0x34) = field<float>(config, 0x44) *
            g_151dbf8.sub_038d490(0x774d2d72, {handle, pid}, 1, nullptr);
        field<float>(params, 0x38) = field<float>(config, 0x40) *
            g_151dbf8.sub_038d490(0x6a01517b, {handle, pid}, 1, nullptr);
        field<U32>(params, 0x24) = field<U32>(config, 0x38);
        field<U32>(params, 0x2c) = field<U32>(config, 0x34);
        field<U32>(params, 0x28) = field<U32>(config, 0x30);
        dispatch<void>(service, 0x10, params);
    }
    else if (!(playerFlags & 2))
    {
        sub_0c84ff0(22, 1);
        sub_0c84ff0(22, 0);
        return 0x0cf10003;
    }

    __builtin_memset(&field<U8>(p, 0xc770), 0, 24);
    field<U8>(p, 0x2f1) &= ~1;
    field<U32>(p, 0xc788) = 0;
    __builtin_memset(&field<U8>(p, 0xc450), 0, 128);
    auto* modifiers = (Unk_JointModifiers*)::operator new(0xd8);
    sub_0a0cec0(modifiers);
    field<Unk_JointModifiers*>(p, 0xc790) = modifiers;
    auto* active = dispatch<Unk_JointModifiers*>(p, 0x308);
    auto*& records = field<Unk_JointModRecord*>(sub_07dea90(p), 0x148);
    records = (Unk_JointModRecord*)sub_0c810b0(72, 4);
    __builtin_memset(records, 0, 48);
    sub_0a0d150(active, 2, sub_0209a80(p, records));
    sub_0a0d150(active, 1, sub_0204eb0(p, records + 1));
    field<U32>(records, 0x30) = 0;
    sub_0a0cf20(field<Unk_JointModifiers*>(p, 0xc790), p);
    sub_05af3d0(&field<Unk_05afd30>(p, 0xc7a0), p);
    sub_05c1c90(&field<U8>(p, 0xca10));

    U32 team = 0xbfca2ef0;
    if (tracker)
        team = field<U32>(g_15d5d40, 0x18 + ptrdiff_t(field<I32>(tracker, 0x214)) * 4);
    else if (void* current = sub_03f2950(g_15d5d40))
        if (void* info = sub_03f2a10(g_15d5d40, current))
            team = field<U32>(info, 8);
    sub_0414650(&field<U8>(p, 0xcb14), team);
    sub_02d3780(&field<U8>(p, 0xcb70), p);
    return p->sub_046c8f0();
}

// @func 0x003a8f10
void* sub_03a8f10(void* dest, const void* src)
{
    auto* dst = static_cast<U8*>(dest);
    auto* from = static_cast<const U8*>(src);
    auto copy = [dst, from](unsigned offset, unsigned size) {
        __builtin_memmove(dst + offset, from + offset, size);
    };
    auto copyEntries = [copy](unsigned offset) {
        for (int i = 0; i < 22; ++i, offset += 24)
        {
            copy(offset, 4);
            copy(offset + 8, 14);
        }
    };
    copy(8, 0xcc);
    for (unsigned i = 0; i < 6; ++i)
    {
        unsigned base = i * 0x1d20;
        copy(base + 0xe0, 24);
        copyEntries(base + 0xf8);
        copy(base + 0x308, 4);
        field<BoundFrame>(dst, base + 0x310) = *(const BoundFrame*)(from + base + 0x310);
        copy(base + 0x370, 16);
        field<BoundFrame>(dst, base + 0x380) = *(const BoundFrame*)(from + base + 0x380);
        copy(base + 0x3e0, 0x31);
        field<BoundFrame>(dst, base + 0x420) = *(const BoundFrame*)(from + base + 0x420);
        copy(base + 0x480, 0x39);
        copy(base + 0x4c0, 0x5c);
        copy(base + 0x520, 0x2c);
        copy(base + 0x550, 0x20);
        copy(base + 0x570, 0x188c);
    }
    copy(0xafa0, 4);
    copyEntries(0xafa8);
    copy(0xb1b8, 4);
    copy(0xb1c0, 12);
    return dest;
}

// @func 0x003a92d0
void sub_03a92d0(NdGameObject* p)
{
    sub_07e27a0(p, new Unk_Targetable(p));
    auto* target = (Unk_Targetable*)sub_07e27b0(p);
    if (!target)
        return;
    static const struct { U32 index, id; } spots[] = {
        {0, 0x4f62cd9d}, {1, 0x9c4fb3b0}, {2, 0x1ec37151}, {14, 0x8e1d5eef},
        {3, 0xf23d57ff}, {4, 0xc7ccd918}, {5, 0xce0d66d3}, {6, 0xbed82340},
        {8, 0x879756d8}, {9, 0x3411880a}, {7, 0xc41df4de}, {10, 0x56b68bd7},
        {11, 0x63470530}, {12, 0xf336091c}, {13, 0xc6c787fb}
    };
    for (auto entry : spots)
    {
        Unk_TargetSpot spot;
        spot.m_attachIdx = FindAttachPoint(p, entry.id);
        target->AddSpot(entry.index, spot);
    }
}

static __m128 forwardAxis(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
    __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 a = x * z + w * y;
    __m128 b = y * z - w * x;
    __m128 c = _mm_setzero_ps() - (x * x + y * y);
    __m128 axis = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    axis = (axis + axis) + _mm_setr_ps(0, 0, 1, 0);
    return axis;
}

// @func 0x003a96b0
bool sub_03a96b0(Process* p, const Unk_Vec4& point)
{
    BoundFrame frame;
    float fov;
    if (!sub_03919c0(&field<U8>(p, 0x1030), &frame, &fov))
        return false;
    auto start = frame.GetLocatorWs().m_pos;
    __m128 q = frame.GetLocatorWs().m_rot.m;
    __m128 axis = forwardAxis(q);
    Unk_Vec4 end(start.m + axis * _mm_set1_ps(150.0f));
    return field<U32>(p, 0x5a0) == 6 && sub_0c74440(point, start, end);
}

// @func 0x003a97e0
const void* sub_03a97e0(Character* p)
{
    void* entry = sub_04aeeb0(p);
    const void* value = entry ? sub_0933eb0(field<U32>(entry, 0x1c)) : nullptr;
    return value ? value : p->Character::vf_3a8();
}

// @func 0x003a9820
void sub_03a9820(PlayerBase* p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    sub_038f370(&field<U8>(p, 0x1030), delta, lo, hi);
    if (void* object = field<void*>(p, 0xc3b0))
        dispatch<void>(object, 0x18, delta, lo, hi);
    if (void* object = field<void*>(p, 0xc3d0))
        dispatch<void>(object, 0x20, delta, lo, hi);
    if (void* object = field<void*>(p, 0xc3c0))
        dispatch<void>(object, 0x18, delta, lo, hi);
    if (void* object = field<void*>(p, 0xc3c8))
        dispatch<void>(object, 0x30, delta, lo, hi);
    if (auto* mods = field<Unk_JointModifiers*>(p, 0xc790))
        sub_0a0d200(mods, delta, lo, hi);
    const int offsets[] = {0xc3b0, 0xc3b8, 0xc3d0, 0xc3c0, 0xc3c8, 0xc3d8, 0xc790};
    for (int offset : offsets)
    {
        auto& address = field<uintptr_t>(p, offset);
        if (address && address >= lo && address < hi)
            address += delta;
    }
    sub_05afd50(&field<Unk_05afd30>(p, 0xc7a0), delta, lo, hi);
    p->PlayerBase::vf_10(delta, lo, hi);
}

// @func 0x003a99e0
void sub_03a99e0(Character* p)
{
    p->Character::vf_348();
    if (g_1524d10[0x50])
        sub_09de680(field<void*>(sub_07dcc00(p), 0x18));
    sub_03a9a90(p);
    dispatch<void>(p, 0xa18);
    sub_0a0d350(field<Unk_JointModifiers*>(p, 0xc790));
    Unk_Vec4 value;
    auto* state = &field<U8>(p, 0xcbe0);
    sub_03adf80(&value, p);
    sub_04e0ab0(state, p, &value, GetProcessDeltaTime());
    if (g_1524d10[0x50])
        sub_09de680(field<void*>(sub_07dcc00(p), 0x18));
}

// @func 0x003a9a90
void sub_03a9a90(Character* p)
{
    auto& flags = field<U8>(p, 0x147);
    flags &= ~1;
    auto* tracker = sub_03f4800(g_15d5d40, p);
    if (!tracker)
        return;
    if ((dispatch<bool>(p, 0x668) || dispatch<bool>(p, 0x6c8) || dispatch<bool>(p, 0x6c0))
        && sub_0381fb0(tracker, 0x19501626, nullptr))
        return;
    auto* first = GetMeNetPlayerTracker(g_15d5d40, 0);
    auto* second = GetMeNetPlayerTracker(g_15d5d40, 1);
    if (!first)
        return;
    if (second) {
        if (field<U32>(first, 0x214) != field<U32>(second, 0x214)
            || field<U32>(tracker, 0x214) != field<U32>(first, 0x214))
            flags |= 1;
    } else if (field<U32>(tracker, 0x214) != field<U32>(first, 0x214))
        flags |= 1;
}

// @func 0x003a9b70
void sub_03a9b70(Process* p, const U32* frames)
{
    field<U32>(p, 0xc2cc) = field<U32>(field<void*>(p, 0xb0), 0x10) - *frames;
}

// @func 0x003a9b90
U32* sub_03a9b90(U32* out, Process* p)
{
    *out = field<U32>(field<void*>(p, 0xb0), 0x10) - field<U32>(p, 0xc2cc);
    return out;
}

// @func 0x003a9bb0
void sub_03a9bb0(PlayerBase* p)
{
    p->PlayerBase::vf_340();
    if (field<I32>(p, 0x1d0) != -1)
        sub_07e4700(&field<Unk_GoParamRequest>(p, 0x1a0), p);
    sub_0a0d2c0(field<Unk_JointModifiers*>(p, 0xc790));
    auto modifier = [p]() { return sub_0a0d160(dispatch<Unk_JointModifiers*>(p, 0x308), 2); };
    if (sub_0a7f180(p, 0xea3f5816) || sub_0a7f240(p) == 0x87280dbf)
        dispatch<void>(modifier(), 0x48);
    else
    {
        dispatch<void>(modifier(), 0x40);
        auto* current = modifier();
        dispatch<void>(current, 0x80, field<U32>(p, 0xc3a4), field<float>(p, 0xc3a8));
    }
    if (sub_0a7f240(p) == 0x87280dbf || (field<U8>(p, 0x5f0) & 2))
        return;

    auto* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    auto* tracker = dispatch<Unk_NetPlayerTracker*>(p, 0x4b8);
    bool remote = !me || !tracker || sub_0388fc0(me) != tracker;
    BoundFrame target;
    void* control = sub_07dcc00(p);
    auto* base = sub_09fad80(control);
    auto* net = sub_09fa650(control, 0x7efa5a21);
    auto& frame = field<BoundFrame>(p, 0xd0);
    if (control && base)
    {
        bool received = net && sub_0391700(&field<U8>(p, 0x1030), &target, remote);
        Locator loc = frame.GetLocatorWs();
        if (received && !(dispatch<float>(net, 8) < 1.0f))
            loc = target.GetLocatorWs();
        else
        {
            Locator start = frame.GetLocatorWs();
            sub_09e6720(base, &start, &loc, dispatch<float>(p, 0x1a0));
            if (received)
            {
                auto goal = target.GetLocatorWs();
                Unk_Vec4 weight(_mm_set1_ps(dispatch<float>(net, 8)));
                loc.m_pos.m += weight.m * (goal.m_pos.m - loc.m_pos.m);
                auto q = sub_0cd19b0(loc.m_rot, goal.m_rot, weight);
                loc.m_rot.m = q.m * UnkV_RsqrtNR(UnkV_Dot4(q.m, q.m));
                if (IsRagdollPhysicalized(p) && !sub_07c0240(p) && sub_08d4bb0(sub_07c01e0(p), 0)
                    && !dispatch<void*>(p, 0x7f8))
                    adjustPosition(p, frame, loc);
            }
        }
        p->sub_07cdd90(loc);
        if (received)
            dispatch<void>(p, 0x1b0, &target);
    }
    if (sub_0a7f240(p) == 0x25d76468)
        field<SsAnimate*>(p, 0xc3b8)->sub_075f690(0);
    if (sub_0a7f240(p) != 0x43b18548)
        sub_03aa4f0(p);
    sub_03aa6e0(p);
    sub_03aa890(p);
}

// @func 0x003aa4f0
void sub_03aa4f0(Process* p)
{
    auto* layer = sub_09fa100(sub_07dcc00((NdGameObject*)p), 0x7339d08c);
    auto& frame = field<BoundFrame>(p, 0xd0);
    Locator start = frame.GetLocatorWs(), delta;
    sub_09e67b0(layer, &start, dispatch<float>(p, 0x1a0), &delta);
    auto& rot = delta.m_rot.m;
    rot *= UnkV_RsqrtNR(UnkV_Dot4(rot, rot));

    // Rotate the local displacement by the owner's current orientation.
    __m128 q = frame.GetLocatorWs().m_rot.m;
    __m128 twice = q + q;
    __m128 yzx = _mm_permute_ps(q, 9);
    __m128 zxy = _mm_permute_ps(q, 0x12);
    __m128 squares = q * twice;
    __m128 zero = _mm_setzero_ps();
    __m128 diag = _mm_set1_ps(1) - _mm_permute_ps(squares, 9) - _mm_permute_ps(squares, 0x12);
    diag = _mm_blend_ps(diag, zero, 8);
    __m128 plus = _mm_blend_ps(zxy * twice + yzx * UnkV_Splat3(twice), zero, 8);
    __m128 minus = _mm_blend_ps(yzx * twice - zxy * UnkV_Splat3(twice), zero, 8);
    __m128 x = _mm_blend_ps(_mm_blend_ps(plus, diag, 1), minus, 4);
    __m128 y = _mm_blend_ps(_mm_blend_ps(diag, minus, 1), plus, 4);
    __m128 z = _mm_blend_ps(_mm_blend_ps(minus, plus, 1), diag, 4);
    __m128 pos = delta.m_pos.m;
    Unk_Vec4 move(UnkV_Splat2(pos) * z + (UnkV_Splat0(pos) * x + UnkV_Splat1(pos) * y));
    dispatch<void>(field<void*>(p, 0xc3d8), 0x20, &move);
    dispatch<void>(field<void*>(p, 0xc3d8), 0x28, &delta.m_rot);
    dispatch<void>(field<void*>(p, 0xc3d8), 0x18);
}

// @func 0x003aa6e0
void sub_03aa6e0(Process* p)
{
    Unk_ProbeResult result = {};
    result.m_t = -1.0f;
    const int outputs[] = {0xc770, 0xc780, 0xc778};
    for (int i = 0; i < 3; ++i)
    {
        int base = 0xc4d0 + i * 0xe0;
        auto* job = &field<Unk_CastJob>(p, base);
        if (!sub_0937210(job))
            continue;
        sub_0923d00("", 0, "");
        float t = sub_0924400(job, field<Unk_Vec4>(p, base + 0xd0), &result);
        field<U64>(p, outputs[i]) = t >= 0.0f ? result.m_surface : 0;
        if (i == 0 && g_181a770[0x6e2])
            field<BoundFrame>(p, 0xd0).GetLocatorWs();
    }
}

// @func 0x003aa890
void sub_03aa890(Process* p)
{
    for (int i = 0; i < 3; ++i)
    {
        auto* job = &field<Unk_CastJob>(p, 0xc4d0 + i * 0xe0);
        if (sub_0937210(job))
            sub_0937230(job);
    }
    alignas(16) U8 filter[0x30] = {};
    field<U32>(filter, 0) = 0x10001a;
    field<Unk_ProcessHandleRec*>(filter, 0x10) = field<Unk_ProcessHandleRec*>(p, 0x78);
    field<U32>(filter, 0x18) = field<U32>(p, 0x8c);
    auto& frame = field<BoundFrame>(p, 0xd0);
    auto* job = &field<Unk_CastJob>(p, 0xc4d0);
    auto& dir = field<Unk_Vec4>(p, 0xc5a0);
    if (field<U32>(p, 0x5a0) - 11 <= 1)
        dir.m = forwardAxis(frame.GetLocatorWs().m_rot.m);
    else
        dir.m = _mm_setr_ps(0, -0.85f, 0, -0.85f);
    sub_0936fc0(job, 1, 16, 0, 11, nullptr, 0);
    sub_0923d00("", 0, "");
    Unk_Vec4 start(frame.GetLocatorWs().m_pos.m + _mm_setr_ps(0, 0.5f, 0, 0.5f));
    sub_0924380(job, &start, &dir, filter, 0.5f);

    U8 index = 0xff;
    const U32 points[] = {0xa5c6681c, 0xd5132d8f};
    for (int i = 0; i < 2; ++i)
    {
        if (!sub_0a053b0(sub_07e05f0(p), &index, points[i]))
            continue;
        Locator loc = GetLocator(sub_07e05f0(p), index);
        __m128 q = loc.m_rot.m;
        __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
        __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
        __m128 a = x * y - w * z;
        __m128 b = y * z + w * x;
        __m128 c = _mm_setzero_ps() - (x * x + z * z);
        __m128 up = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
        up = (up + up) + _mm_setr_ps(0, 1, 0, 0);
        if (i)
            up = _mm_setzero_ps() - up;
        __m128 end = loc.m_pos.m + up * _mm_set1_ps(0.25f);
        int base = i ? 0xc5b0 : 0xc690;
        auto* side = &field<Unk_CastJob>(p, base);
        sub_0936fc0(side, 1, 16, 0, 11, nullptr, 0);
        auto& offset = field<Unk_Vec4>(p, base + 0xd0);
        offset.m = end - loc.m_pos.m;
        sub_0923d00("", 0, "");
        sub_0924380(side, &loc.m_pos, &offset, filter, 0.25f);
    }
}

// @func 0x003aad70
void sub_03aad70(Character* p)
{
    sub_05ecfe0(p);
    p->Character::vf_350();
    sub_0a0d3e0(field<Unk_JointModifiers*>(p, 0xc790));
    if (field<U8>(p, 0xc2c0))
    {
        float& timer = field<float>(p, 0xc2c8);
        if (timer <= 0.0f)
        {
            if (void* object = dispatch<void*>(p, 0x718))
            {
                alignas(32) U8 params[0xa0] = {};
                field<Unk_ProcessHandleRec*>(params, 0x20) = field<Unk_ProcessHandleRec*>(p, 0x78);
                field<U32>(params, 0x28) = field<U32>(p, 0x8c);
                field<float>(params, 0x4c) = field<float>(params, 0x54) = 1.0f;
                field<U16>(params, 0x58) = 0xa0;
                field<float>(params, 0x7c) = 1.0f;
                dispatch<void>(object, 0x6d0, 0, params);
            }
            timer += field<float>(p, 0xc2c4);
        }
        timer -= GetProcessDeltaTime();
    }
    auto* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    auto* other = me ? sub_0388fc0(me) : nullptr;
    if (other && resolve(other, 8) == p)
    {
        U8 active = 0;
        U32 a = 0, b = 0, c = 0, d = 0;
        bool valid = sub_0391d60(&field<U8>(p, 0x1030), &active, &a, &b, &c, &d);
        (active && valid ? sub_0ad0180 : sub_0ad0260)((IDrawControl*)sub_07e0050(p));
        return;
    }
    bool hidden = sub_0037ca0(p, dispatch<void*>(p, 0x9d0), 0, 0);
    auto setHidden = hidden ? sub_0ad0180 : sub_0ad0260;
    setHidden((IDrawControl*)sub_07e0050(p));
    for (int i = 0; i < 8; ++i)
        if (Process* child = resolve(p, 0xc300 + i * 16))
            setHidden((IDrawControl*)sub_07e0050(child));
}

// @func 0x003ab160
U32 sub_03ab160(Process* p, void* control)
{
    U32 result = sub_09f8fa0(control, 0x4ec2d815);
    if (I32(result) > 0)
        return result;
    AllocateOverlays(control, 0x427a8238, false);
    auto* ids = (const U32*)LookupPointer(0x620d6dd4);
    auto* count = (const I32*)LookupPointer(0x2e82d63a);
    for (I32 i = 0; i < *count; ++i)
        field<Unk_AnimOverlays*>(control, 0x48)->sub_09ee180(ids[i], false);
    sub_09f8a20(control, 0x2dcf3713, 1, 5, 1);
    sub_09f8a20(control, 0xd7d78739, 1, 6, 1);
    sub_09f8f30(control);

    U32 key = 0x76655cc5;
    Unk_AnimStateLayerParams params;
    sub_09f8590(&params);
    params.m_mode = params.m_08 = 1;
    params.m_priority = 14;
    params.m_0c = 5;
    params.m_10 = (U64(0x20000) << 32) | 40;
    field<U32*>(&params, 0x28) = &key;
    field<U32>(&params, 0x30) = 1;
    field<U8>(&params, 0x34) = 1;
    sub_09f8b50(control, 0x7339d08c, &params);
    sub_09f8ea0(control, 0x7efa5a21, 1, 16);
    sub_09f8c60(control, 0x4f0cff90, 1, 502);
    sub_09f8d80(control, 0xdd631c58, 1, 500);
    sub_09f8590(&params);
    params.m_mode = params.m_08 = 1;
    params.m_priority = 17;
    params.m_0c = 3;
    params.m_10 = (U64(0x20000) << 32) | 8;
    sub_09f8b50(control, 0xd0585b29, &params);
    params.m_priority = 18;
    sub_09f8b50(control, 0xb63345d6, &params);
    for (int i = 0; i < 5; ++i)
        sub_09f8b50(control, 0, &params);
    result = sub_09f9160(control, 0);
    if (I32(result) <= 0)
        sub_09fa580(control, 0x7efa5a21, &field<U8>(p, 0x1030));
    return result;
}

// @func 0x003ab390
Locator sub_03ab390(PlayerBase* p, U32 id)
{
    if (id != 0x3a83fc57)
        return sub_046cf40(p, id);
    void* attach = sub_07e3df0(p);
    auto pos = GetLocator(attach, FindAttachPoint(p, 0x9c4fb3b0)).m_pos;
    sub_0391c90(&field<U8>(p, 0x1030), &pos);
    return Locator(pos.m, field<BoundFrame>(p, 0xd0).GetLocatorWs().m_rot.m);
}

// @func 0x003ab430
U32 sub_03ab430(Process* p)
{
    const void* config = LookupPointer(0xcc7f36e6);
    if (!config)
        return 0;
    alignas(32) U8 params[0x80] = {};
    field<U32>(params, 0x10) = 2;
    field<U32>(params, 0x14) = *(const U32*)config;
    field<const void*>(params, 0x48) = config;
    field<float>(params, 0x50) = 1.0f;
    field<float>(params, 0x54) = -1.0f;
    params[0x59] = params[0x5b] = params[0x70] = 1;
    dispatch<void>(p, 0x380, params);
    auto* body = field<Unk_CompositeBodyData*>(p, 0x210);
    if (!body)
        return 0;
    auto* tracker = GetMeNetPlayerTracker(g_15d5d40, 0);
    U32 group = tracker && field<U32>(tracker, 0x214) == field<U32>(p, 0x1028) ? 7 : 6;
    sub_091dc40(body, 0x3c9e3b58);
    sub_091dd60(body, group);
    for (U32 i = 0; i < field<U32>(body, 0x10); ++i)
    {
        auto* part = (RigidBody*)(field<U8*>(body, 0x48) + i * 0x120);
        if (sub_0907650((const RigidBody*)part) == 0x19d64d2a || !(field<U8>(part, 0xad) & 0xe0))
            sub_0909800(part, 0x4012300);
    }
    sub_091e0f0(body, true);
    sub_091c500(body, 2);
    sub_091e040(body, 13);
    field<U8>(body, 0) |= 2;
    if (field<U32>(body, 0x2c) > 1)
    {
        void* entry = field<void**>(body, 0x78)[1];
        field<U8>(entry, 0xab) = 1;
        field<float>(entry, 0x8c) = 0.15f;
    }
    return 0;
}

// @func 0x003ab600
float sub_03ab600(Character* p, U8 index)
{
    auto* sys = (Unk_AttachSystem*)sub_07e3df0(p);
    if (!sys || field<U32>(p, 0x5a0) == 4)
        return 1.0f;
    U32 id = GetPointSpec(sys, index)->m_id;
    sub_03ed940(g_15d5d40);
    auto* table = (const U8*)LookupPointer(0x8e44e12c);
    if (table)
    {
        struct Entry { U32 id; float value; U8 pad[8]; };
        U32 count = *(const U32*)(table + 0x10);
        auto* entries = *(const Entry* const*)(table + 0x18);
        for (U32 i = 0; i < count; ++i)
            if (entries[i].id == id)
                return entries[i].value;
    }
    return 1.0f;
}

// @func 0x003ab6a0
U32 sub_03ab6a0()
{
    return 0xcde4b742;
}

// @func 0x003ab6b0
float sub_03ab6b0(Process* p)
{
    auto* tracker = sub_03f1850(g_15d5d40, field<U32>(p, 0x1024));
    if (!tracker)
        return 1.0f;
    auto* settings = (const float*)LookupPointer(sub_0389890(tracker));
    I32 frames = I32(field<U32>(field<void*>(p, 0xb0), 0x10) - field<U32>(p, 0xc228));
    float t = float(frames) / 300.0f / settings[10];
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    // Q14: the (1 - t) product is formed first, as in the image.
    float a = (1.0f - t) * settings[11];
    return 1.0f - (t * 0.0f + a);
}

// @func 0x003ab740
void sub_03ab740(Process* p, const U32* value)
{
    field<U32>(p, 0xc22c) = *value;
}

// @func 0x003ab750
bool sub_03ab750(Process* p)
{
    Process* target = dispatch<Process*>(p, 0x7f8);
    return target && sub_05e18c0(target);
}

// @func 0x003ab770
Unk_ProcessHandle sub_03ab770(Process* p)
{
    return sub_05ed730(p);
}

// @func 0x003ab780
Unk_ProcessHandle sub_03ab780(Process* p)
{
    return sub_05ed840(p);
}

// @func 0x003ab790
void sub_03ab790(PlayerBase* p, void* arg)
{
    p->PlayerBase::vf_2f8((U64)arg);
    Unk_EffInfo info;
    void* holder = field<void*>(p, 0x160);
    using Prepare = void (*)(void*, Unk_EffInfo*, void*, PlayerBase*, void*, void*, void*,
                             PlayerBase*, bool, bool, bool, int);
    Prepare prepare = field<Prepare>(field<void*>(holder, 0), 0x38);
    bool a = dispatch<bool>(p, 0x3d0);
    bool b = dispatch<bool>(p, 0x878);
    bool c = dispatch<bool>(p, 0x808);
    prepare(holder, &info, arg, p, &field<U8>(p, 0xc770), &field<U8>(p, 0xc780),
            &field<U8>(p, 0xc778), p, a, b, c, 0);
    auto handle = dispatch<Unk_ProcessHandle>(p, 0x830);
    field<Unk_ProcessHandleRec*>(&info, 0x30) = handle.m_pRec;
    field<U32>(&info, 0x38) = handle.m_id;
    dispatch<void>(field<void*>(p, 0x160), 0x40, &info);
}

// @func 0x003ab8c0
void* sub_03ab8c0(Process* p)
{
    void* entry = field<void*>(p, 0xc3c8);
    return entry ? entry : g_1520548;
}

// File-local view of one 16-byte handle slot of the array at +0xc300.
struct HandleSlot { U8 pad[0xc300]; Unk_ProcessHandle handle; };
static inline const Unk_ProcessHandle& handleSlot(const void* p, ptrdiff_t index)
{
    return ((const HandleSlot*)((const U8*)p + index * 16))->handle;
}

// @func 0x003ab8e0
Process* sub_03ab8e0(Process* p)
{
    float a, b;
    if (Process* target = sub_0391f40(&field<U8>(p, 0x1030), &a, &b))
        return target;
    // Sign-extended, then compared unsigned (movsxd; cmp 8; ja).
    const size_t index = field<I32>(p, 0xc3a0);
    return index <= 8 ? Unk_ProcessFromHandle(handleSlot(p, index)) : nullptr;
}

// @func 0x003ab9a0
Process* sub_03ab9a0(Process* p, I32 index)
{
    return Unk_ProcessFromHandle(handleSlot(p, index));
}

// @func 0x003aba30
Process* sub_03aba30(Process* p)
{
    return Unk_ProcessFromHandle(field<Unk_ProcessHandle>(p, 0xc2e0));
}

// @func 0x003abac0
Process* sub_03abac0(Process* p)
{
    return Unk_ProcessFromHandle(field<Unk_ProcessHandle>(p, 0xc2f0));
}

// @func 0x003abb50
void sub_03abb50(Character* p)
{
    auto* tracker = dispatch<Unk_NetPlayerTracker*>(p, 0x4b8);
    auto* related = tracker ? sub_0388fc0(tracker) : nullptr;
    float target = sub_04695b0(p, related ? related : tracker);
    float dt = GetProcessDeltaTime();
    float x = dt * 10.0f;
    float decay = 1.0f / (1.0f + x + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    auto& value = field<float>(p, 0x101c);
    auto& velocity = field<float>(p, 0x1020);
    float error = value - target;
    float step = dt * (velocity + 10.0f * error);
    velocity = decay * (velocity - 10.0f * step);
    value = target + decay * (error + step);
    float high = (value - 0.5f) * 2.0f, low = value * 2.0f;
    Unk_Vec4 weights(_mm_setr_ps(high < 0 ? 0 : high, low > 1 ? 1 : low, 0, 0));
    sub_07deaa0(p, &weights);
    auto*& props = field<void*>(p, 0xfe0);
    for (U32 i = 0; i < field<U32>(props, 0x38); ++i)
        if (Process* prop = sub_07a9990(props, i))
            sub_07deaa0((NdGameObject*)prop, &weights);
    for (int i = 0; i < 8; ++i)
        if (Process* child = resolve(p, 0xc300 + i * 16))
            sub_07deaa0((NdGameObject*)child, &weights);
}

// @func 0x003abd70
void sub_03abd70(NetCharacter* p, void* data)
{
    auto& selected = field<I32>(p, 0xc3a0);
    selected = field<signed char>(data, 0x49);
    field<U32>(p, 0xc3a4) = field<U32>(data, 0x4c);
    field<U32>(p, 0xc3a8) = field<U32>(data, 0x50);
    auto& flags = field<U16>(p, 0xcc10);
    flags = (flags & ~0x100) | (field<U8>(data, 0x81) << 8);
    auto*& props = field<void*>(p, 0xfe0);
    I32 index = sub_07a96d0(props, 2);
    auto* pack = index == -1 ? nullptr : (NdGameObject*)sub_07a9990(props, index);
    Process* dropped = resolve(p, 0xff8);
    bool visible = dropped && !sub_0ad0560((IDrawControl*)sub_07e0050(dropped), -1);

    for (int i = 0; i < 8; ++i)
    {
        U32 id = sub_03eb320(g_15d5d40, field<U32>(data, 4 * i));
        int offset = 0xc300 + 16 * i;
        auto& handle = field<Unk_ProcessHandle>(p, offset);
        auto* item = (ProcessWeaponBase*)resolve(p, offset);
        if (!id)
        {
            if (item)
            {
                sub_0a7f5b0(item);
                assignHandle(handle, nullptr);
            }
            continue;
        }
        if (item && sub_06c0f30(item) == id)
        {
            sub_06c2310(item, field<U8>(data, 0x40 + i));
            dispatch<void>(item, 0x730, U32(field<U16>(data, 0x30 + 2 * i)), 0);
        }
        else
        {
            Unk_WeaponSpawnData spawn;
            spawn.m_40 = (U64)field<Unk_ProcessHandleRec*>(p, 0x78);
            spawn.m_48 = field<U32>(p, 0x8c);
            spawn.m_58 = 0x61a48e01;
            spawn.m_5c = 0x19d64d2a;
            spawn.m_78 = id;
            spawn.m_a0 = field<U16>(data, 0x30 + 2 * i);
            spawn.m_a2 = field<U8>(data, 0x40 + i);
            if (auto* replacement = (ProcessWeaponBase*)sub_06be8f0(&spawn))
            {
                assignHandle(handle, replacement);
                if (item)
                    sub_0a7f5b0(item);
                item = replacement;
            }
            else if (!item)
                continue;
        }

        if (i == selected)
        {
            U32 joint = field<U32>(p, 0xc3a4) ? 0x61a48e01 : 0xe446a2ce;
            item->sub_07d47f0(p, item->sub_07d4ae0(joint).m_value);
            field<Locator>(item, 0x3f0) = Locator(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
            dispatch<void>(item, 0xc8, g_1769bb0.field_f8);
            if (i != 4)
                item->sub_06c0730();
            auto* anim = (U8*)item->sub_06c05a0();
            if (anim && anim[0x8c])
                sendMoveEvent(item, 0x271af020, {}, {});
        }
        else
        {
            if (auto* anim = (U8*)item->sub_06c05a0())
            {
                if (field<U32>(anim, 0x38) == 1)
                {
                    item->sub_07d47f0(pack, g_115ae20.m_value);
                    if (!anim[0x8c])
                    {
                        if (visible)
                            item->sub_06c0960();
                        else if (((const U8*)sub_06bfbf0(item))[0x70])
                            item->sub_06c0730();
                    }
                    dispatch<void>(item, 0xc8, g_1769bb0.field_108);
                }
                if (anim[0x8c])
                {
                    sendMoveEvent(item, 0xf57ba7ff, {}, {});
                    item->sub_06c0960();
                }
            }
            item->sub_07d5010(item->sub_06c2040());
            field<Locator>(item, 0x3f0) = item->GetWeaponHolsterOffset();
        }

        if (sub_0bebb00(field<Unk_TypeRecord*>(item, 0x38), 0x9a3a9808))
        {
            U8 mode = field<U8>(data, 0x84) & 3;
            dispatch<void>(item, 0x780, field<float>(data, 0x88));
            if (mode == 0)
                sendMoveEvent(item, 0xea149113, {}, {});
            else if (mode == 1 || mode == 2)
                sendMoveEvent(item, 0xca94f99b, {}, {});
        }
        if (sub_0bebb00(field<Unk_TypeRecord*>(item, 0x38), 0x9df97f47))
            field<U32>(item, 0x9b0) = field<U8>(data, 0x48) & (1 << i) ? 10000 : 0;
    }

    syncSpawnedObject(p, data, false);
    syncSpawnedObject(p, data, true);
    if (Process* last = resolve(p, 0xc370))
        sendMoveEvent(last, field<U8>(data, 0x80) ? 0xf94e2f06 : 0xd935c371, {}, {});
    auto* player = (PlayerBase*)p;
    if (props)
    {
        if (field<U8>(data, 0x83))
        {
            if (!resolve(p, 0xff8))
            {
                Locator pose = field<BoundFrame>(p, 0xd0).GetLocatorWs();
                player->sub_046de50(&pose);
            }
        }
        else
        {
            sub_07aaaf0(props, 2);
            player->sub_046e3d0();
        }
    }
    WeaponSetWeaponOverlayBase(p, dispatch<void*>(p, 0x720));
}

// @func 0x003acdc0
void sub_03acdc0(NetCharacter* p)
{
    sub_03ace20(p);
    sub_02d3410(&field<U8>(p, 0xcb70));
    sub_03a8300(p);
    if (void* anim = field<void*>(p, 0xc3b8))
        dispatch<void>(anim, 0x28);
    if (void* object = field<void*>(p, 0xc3c8))
        dispatch<void>(object, 0x10);
    sub_046a570(p);
}

// @func 0x003ace20
void sub_03ace20(Process* p)
{
    if (resolve(p, 0xc380))
        sub_04b9c70((ProcessCharacterSyncNew*)resolve(p, 0xc380), p);
}

// @func 0x003acf50
bool sub_03acf50(Process* p)
{
    return field<U32>(p, 0x5a0) - 1 < 3;
}

// @func 0x003acf60
bool sub_03acf60(Process* p)
{
    return field<U32>(p, 0x5a0) == 4;
}

// @func 0x003acf70
U32 sub_03acf70()
{
    return 32;
}

// @func 0x003acf80
Locator sub_03acf80(Process* p, U32 index)
{
    return field<Locator>(p, 0xc450 + (index < 4 ? index : 0) * 32);
}

// @func 0x003acfd0
void sub_03acfd0(Process* p, const Locator* value, U32 index)
{
    if (index < 4)
        (&field<Locator>(p, 0xc450))[index] = *value;
}

// @func 0x003ad000
float sub_03ad000(Process* p)
{
    return field<float>(p, 0xc1f8);
}

// @func 0x003ad010
void sub_03ad010(PlayerBase* p)
{
    auto& flags = field<U16>(p, 0xcc10);
    if ((flags & 12) != 12)
    {
        bool show = flags & 4;
        if (show)
            p->sub_046e830(-1);
        else
            sub_0acf840(sub_07e0050(p), -1);
        for (int i = 0; i < 8; ++i)
        {
            const auto& h = field<Unk_ProcessHandle>(p, 0xc300 + i * 16);
            Unk_BoxedValue response, first = {0, 0, 2}, second = {}, third = {}, fourth = {};
            sub_0a71ca0(&response, nullptr, 0, show ? 0x271af020 : 0xf57ba7ff,
                        h.m_pRec, h.m_id, &first, &second, &third, &fourth);
        }
    }
    flags = (flags & ~12) | ((flags & 4) << 1) | 4;
}

// @func 0x003ad210
Unk_NetPlayerTracker* sub_03ad210(Process* p)
{
    return Unk_NetIsNetGame() ? sub_03f1850(g_15d5d40, field<U32>(p, 0x1024)) : nullptr;
}

// @func 0x003ad240
void sub_03ad240(Process* p)
{
    field<SsAnimate*>(p, 0xc3b8)->sub_075f690(1);
}

// @func 0x003ad260
void Unk_NetCharacterState::Update()
{
    sub_07e99a0((U8*)this);
    auto* p = (PlayerBase*)m_pOwner;
    void* snapshot = &field<U8>(p, 0x1030);
    sub_0392ca0(snapshot, p);
    sub_0391e70(snapshot, &field<U8>(p, 0xfa0));
    dispatch<void>(p, 0x7a0);
    dispatch<void>(dispatch<void*>(p, 0x370), 0x20);
    field<U32>(p, 0xc228) = field<U32>(p, 0xc22c);
    sub_04d5030(&field<U8>(p, 0xc240), p);
    sub_04d5930(&field<U8>(p, 0xc240), p);
    dispatch<void>(field<void*>(p, 0xc3b0), 0x20);
    dispatch<void>(field<void*>(p, 0xc3d0), 0x18);
    auto& frame = field<BoundFrame>(p, 0xd0);
    if (!dispatch<bool>(p, 0x6c0))
    {
        if (void* region = sub_07e29c0(p))
        {
            Unk_Vec4 pos = frame.GetLocatorWs().m_pos;
            sub_07fe1f0((Unk_07fde00*)region, (float*)&pos, p, 0, 0.0f);
        }
    }

    float yaw = 90, pitch = 45;
    if (!sub_0a7f180(p, 0x25d76468))
    {
        alignas(16) U8 storage[sizeof(BoundFrame)];
        auto* view = (BoundFrame*)storage;
        sub_0a7b8e0(view);
        float fov = 75;
        sub_03919c0(snapshot, view, &fov);
        Unk_Vec4 look(forwardAxis(view->GetLocatorWs().m_rot.m));
        Unk_Vec4 facing(forwardAxis(frame.GetLocatorWs().m_rot.m));
        __m128 vertical = _mm_setr_ps(0, 1, 0, 0);
        if (void* attach = sub_07e05f0(p))
        {
            U8 a = 0xff, b = 0xff;
            if (sub_0a053b0(attach, &a, 0xc2c715dc) && sub_0a053b0(attach, &b, 0x7141cb0e))
            {
                auto first = GetLocator(attach, a);
                auto second = GetLocator(attach, b);
                __m128 axis = _mm_blend_ps(first.m_pos.m - second.m_pos.m, _mm_setzero_ps(), 2);
                __m128 norm = UnkV_Dot3(axis, axis);
                __m128 fallback = _mm_set_ss(1);
                axis = _mm_blendv_ps(fallback, axis * UnkV_RsqrtNR(norm),
                                     _mm_cmpgt_ps(norm, _mm_set1_ps(1.0e-30f)));
                facing.m = _mm_permute_ps(axis * fallback - _mm_permute_ps(axis, 9) * vertical, 9);
            }
        }
        float dot = _mm_cvtss_f32(UnkV_Dot3(look.m, vertical));
        dot = dot < -1 ? -1 : (dot <= 1 ? dot : 1);
        float degrees = __builtin_acosf(dot) * 57.29578f - 90.0f;
        pitch += __builtin_fabsf(degrees / 90.0f) * degrees;
        __m128 q = frame.GetLocatorWs().m_rot.m;
        __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
        __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
        __m128 a = x * y - w * z;
        __m128 b = y * z + w * x;
        __m128 c = _mm_setzero_ps() - (x * x + z * z);
        __m128 axis = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
        Unk_Vec4 up((axis + axis) + vertical);
        yaw += sub_0c6fd60(look, facing, up);
    }
    auto* data = sub_09fa7b0(sub_07dcc00(p));
    auto approach = [](float& value, float target) {
        target = target > 0 ? target : 0;
        target = target < 1 ? target : 1;
        float dt = GetProcessDeltaTime();
        float step = dt > 0 ? dt : 0;
        float change = target - value;
        value += change < 0 ? (change > -step ? change : -step) : (change < step ? change : step);
    };
    approach(field<float>(data, 0x64), yaw / 180.0f);
    approach(field<float>(data, 0x68), pitch / 90.0f);
    field<U8>(p, 0xcc10) &= ~1;
    sub_03ad010(p);
    if (g_15f8988[0x23])
    {
        dispatch<void*>(p, 0x818);
        sub_05c1ee0();
    }
    auto* tracker = sub_03f1850(g_15d5d40, field<U32>(p, 0x1024));
    auto* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (tracker && !sub_0384e30(tracker) && me &&
        field<I32>(tracker, 0x214) == field<I32>(me, 0x214) && sub_0388fc0(me) != tracker)
    {
        auto info = GetTeamInfo(g_15d5d40, field<I32>(tracker, 0x214), field<I32>(me, 0x214), true);
        U32 color = info.m_08[0];
        const float scale = 1.0f / 255.0f;
        Unk_Vec4 rgba(_mm_setr_ps((color & 255) * scale, ((color >> 8) & 255) * scale,
                                  ((color >> 16) & 255) * scale, (&g_1526220)[field<I32>(me, 0x1e4)]));
        dispatch<void>(p, 0x298, &rgba, 2);
    }
    p->sub_046ce20();
    auto* item = (ProcessWeapon*)sub_067b840(dispatch<Process*>(p, 0x720));
    if (item)
    {
        bool current = dispatch<bool>(item, 0x6e8);
        bool desired = field<U8>(p, 0xcc11) & 1;
        if (!current && desired)
            item->StartContinuousFire(0, nullptr, false);
        else if (current && !desired)
            item->StopContinuousFire();
        if (field<U8>(p, 0xcc11) & 1)
            sendMoveEvent(item, 0x277ec646, {}, {});
    }
}


Unk_StateRecord g_15c2278;

// @func 0x003adaa0
Unk_ProcessStateObj* sub_03adaa0(const Unk_StateRecord* record, void*)
{
    static_assert(sizeof(NetCharacter_Active) == 0x18, "state allocation");
    auto* state = new NetCharacter_Active;
    state->m_pRecord = record;
    return state;
}

// @func 0x003adad0
bool sub_03adad0(Process* p)
{
    return sub_0a802a0(p, &g_15c2278);
}

Unk_StateRecord g_15c2298;

// @func 0x003adae0
Unk_ProcessStateObj* sub_03adae0(const Unk_StateRecord* record, void*)
{
    static_assert(sizeof(NetCharacter_Idle) == 0x20, "state allocation");
    auto* state = new NetCharacter_Idle;
    state->field_18 = 0;
    state->m_pRecord = record;
    return state;
}

// @func 0x003adb20
bool sub_03adb20(Process* p)
{
    return sub_0a802a0(p, &g_15c2298);
}

Unk_StateRecord g_15c22b8;

// @func 0x003adb30
Unk_ProcessStateObj* sub_03adb30(const Unk_StateRecord* record, void*)
{
    static_assert(sizeof(NetCharacter_NetMove) == 0x18, "state allocation");
    auto* state = new NetCharacter_NetMove;
    state->m_pRecord = record;
    return state;
}

// @func 0x003adb60
bool sub_03adb60(Process* p)
{
    return sub_0a802a0(p, &g_15c22b8);
}

Unk_StateRecord g_15c22d8;

// @func 0x003adb70
Unk_ProcessStateObj* sub_03adb70(const Unk_StateRecord* record, void*)
{
    static_assert(sizeof(NetCharacter_Script) == 0x18, "state allocation");
    auto* state = new NetCharacter_Script;
    state->m_pRecord = record;
    return state;
}

// @func 0x003adba0
bool sub_03adba0(Process* p)
{
    return sub_0a802a0(p, &g_15c22d8);
}

// @func 0x003adbb0
void sub_03adbb0(Process* p, Process* action)
{
    sub_03ace20(p);
    Unk_ProcessHandle h;
    h.m_pRec = action ? field<Unk_ProcessHandleRec*>(action, 0x78) : nullptr;
    h.m_id = action ? field<U32>(action, 0x8c) : 0;
    field<Unk_ProcessHandle>(p, 0xc380) = h;
    dispatch<void>(p, 0x9f8);
}

Unk_StateRecord g_15c22f8;

// @func 0x003adc00
Unk_ProcessStateObj* sub_03adc00(const Unk_StateRecord* record, void*)
{
    static_assert(sizeof(NetCharacter_NetMelee) == 0x20, "state allocation");
    auto* state = new NetCharacter_NetMelee;
    state->m_pRecord = record;
    return state;
}

// @func 0x003adc30
bool sub_03adc30(Process* p)
{
    return sub_0a802a0(p, &g_15c22f8);
}

// @func 0x003adc40
void sub_03adc40(Character* p)
{
    sub_00375a0(p);
}

// @func 0x003adc50
bool sub_03adc50(Process* p)
{
    return (field<U8>(p, 0xcc10) & 0x20) != 0;
}

// @func 0x003adc60
bool sub_03adc60(Process* p)
{
    return (field<U8>(p, 0xcc10) & 0x10) != 0;
}

// @func 0x003adc70
bool sub_03adc70(Process* p)
{
    return (field<U8>(p, 0xcc10) & 0x40) != 0;
}

// @func 0x003adc80
bool sub_03adc80(Process* p)
{
    return (field<U8>(p, 0xcc10) & 0x80) != 0;
}

// @func 0x003adc90
bool sub_03adc90(Process* p)
{
    return (field<U8>(p, 0xcc11) & 2) != 0;
}

// @func 0x003adca0
float sub_03adca0(Process* p)
{
    return field<float>(p, 0xcb68);
}

// @func 0x003adcb0
void* sub_03adcb0(Process* p)
{
    if (field<U8>(p, 0x5f0) & 2)
        return dispatch<void*>(p, 0xa10);
    return dispatch<void*>(p, 0x9e8);
}

// @func 0x003adcd0
void sub_03adcd0(Process* p) // FrontEndHide [N]
{
    RECON_ASSERT(field<U8>(p, 0x5f0) & 2, "m_isMenuPlayer", kSource, "FrontEndHide", 2218);
    BoundFrame frame(field<BoundFrame>(p, 0xd0));
    auto* obj = (NdGameObject*)p;
    RECON_ASSERT(sub_07dcc00(obj), "GetAnimControl()", kSource, "FrontEndHide", 2221);
    RECON_ASSERT(sub_09fad80(sub_07dcc00(obj)), "GetAnimControl()->GetBaseStateLayer()", kSource, "FrontEndHide", 2222);
    RequestTransitionByFinalState(sub_09fad80(sub_07dcc00(obj)), 0xe4c14819, &frame, nullptr);
    field<I32>(p, 0xc2d8) = 0;
}

// @func 0x003addf0
void sub_03addf0(Process* p, float seconds)
{
    I32& stamp = field<I32>(p, 0xc2d8);
    if (!(float(stamp) / 300.0f > 0.0f))
        sub_0a750c0(&stamp, seconds);
}

// @func 0x003ade20
U32 sub_03ade20(Process* p)
{
    auto* tracker = sub_03f1850(g_15d5d40, field<U32>(p, 0x1024));
    return tracker ? field<U32>(tracker, 0x500) + 2 : 2;
}

// @func 0x003ade50
const void* sub_03ade50()
{
    return LookupPointer(0xcc7f36e6);
}

Unk_StateRecord g_15c2318;

// @func 0x003ade60
Unk_ProcessStateObj* sub_03ade60(const Unk_StateRecord* record, void*)
{
    static_assert(sizeof(NetCharacter_FrontEnd) == 0x20, "state allocation");
    auto* state = new NetCharacter_FrontEnd;
    state->m_pRecord = record;
    return state;
}

// @func 0x003ade90
bool sub_03ade90(Process* p)
{
    return sub_0a802a0(p, &g_15c2318);
}

// @func 0x003adea0
void* sub_03adea0(void*, void* mem)
{
    auto* p = static_cast<NetCharacter*>(mem ? mem : ::operator new(0xcc20));
    sub_03af610(p);
    return p;
}

// @func 0x003aded0
Process* sub_03aded0(Process* p)
{
    return p && Unk_TypeRecordIsA(field<void*>(p, 0x38), g_15c2338) ? p : nullptr;
}

// @func 0x003adf10
Process* sub_03adf10(Process* p)
{
    return p && Unk_TypeRecordIsA(field<void*>(p, 0x38), g_15c2338) ? p : nullptr;
}

// @func 0x003adf50
bool sub_03adf50(Process* p)
{
    return !dispatch<bool>(p, 0x6c0) && (field<U8>(p, 0xcc11) & 4);
}

// @func 0x003adf80
void* sub_03adf80(void* out, Process* p)
{
    void* object = field<void*>(p, 0xc3d8);
    field<void (*)(void*, void*)>(field<void*>(object, 0), 0x50)(out, object);
    return out;
}

// @func 0x003adfa0
void sub_03adfa0(Process* p, void* data, U32 flags)
{
    for (U32 i = 0; i < 7; ++i)
        if (void* object = dispatch<void*>(p, 0x998, i))
            dispatch<void>(object, 0x298, data, flags);
}

// @func 0x003ae0e0
void* sub_03ae0e0(Process* p)
{
    return &field<U8>(p, 0xcb70);
}

// @func 0x003ae0f0
void* sub_03ae0f0(Process* p)
{
    return &field<U8>(p, 0xf80);
}

// @func 0x003ae100
void* sub_03ae100(Process* p)
{
    return field<void*>(p, 0xc790);
}

// @func 0x003ae110
void* sub_03ae110(Process* p)
{
    return field<void*>(p, 0xc790);
}

// @func 0x003ae120
U32 sub_03ae120()
{
    return 3;
}

// @func 0x003ae130
void* sub_03ae130(void* out)
{
    __builtin_memset(out, 0, 16);
    return out;
}

// @func 0x003ae140
void* sub_03ae140(Process* p)
{
    return field<void*>(p, 0xc770);
}

// @func 0x003ae150
void* sub_03ae150(Process* p)
{
    return dispatch<void*>(p, 0x718);
}

// @func 0x003ae160
const void* sub_03ae160(Process* p)
{
    return dispatch<void*>(p, 0x718);
}

// @func 0x003ae170
void* sub_03ae170(Process* p)
{
    return field<void*>(p, 0x1008);
}

// @func 0x003ae180
void* sub_03ae180(Process* p)
{
    return field<void*>(p, 0x1008);
}

// @func 0x003ae190
Locator sub_03ae190(Process* p)
{
    return field<BoundFrame>(p, 0xc3e0).GetLocatorWs();
}

// @func 0x003ae1b0
Process* sub_03ae1b0(Process* p)
{
    return Unk_ProcessFromHandle(field<Unk_ProcessHandle>(p, 0xc380));
}

// @func 0x003ae240
Unk_ProcessHandle sub_03ae240(Process* p)
{
    // Only the record and id are copied (32-bit id load in the image; pad_0c is not read).
    const Unk_ProcessHandle& src = field<Unk_ProcessHandle>(p, 0xc380);
    Unk_ProcessHandle h;
    h.m_pRec = src.m_pRec;
    h.m_id = src.m_id;
    return h;
}

// @func 0x003ae250
void* sub_03ae250(Process* p)
{
    return &field<U8>(p, 0xca10);
}

// @func 0x003ae260
void* sub_03ae260(Process* p)
{
    return &field<U8>(p, 0xca10);
}

// @func 0x003ae270
void* sub_03ae270(Process* p)
{
    return &field<U8>(p, 0xcb14);
}

// @func 0x003ae280
U32 sub_03ae280(Process* p)
{
    return field<U32>(p, 0x6cc);
}

// @func 0x003ae290
void* sub_03ae290(Process* p)
{
    return field<void*>(p, 0x6d0);
}

// @func 0x003ae2a0
bool sub_03ae2a0()
{
    return true;
}

// @func 0x003ae2b0
bool sub_03ae2b0()
{
    return false;
}

// @func 0x003ae2c0
bool sub_03ae2c0()
{
    return false;
}

// @func 0x003ae2d0
void* sub_03ae2d0(Process* p)
{
    return field<void*>(p, 0x1010);
}

// @func 0x003ae2e0
void* sub_03ae2e0(Process* p)
{
    return field<void*>(p, 0x1010);
}

// @func 0x003ae2f0 sym=_ZN19NetCharacter_ActiveD2Ev
NetCharacter_Active::~NetCharacter_Active() = default;

// @func 0x003ae300 sym=_ZN19NetCharacter_ActiveD0Ev
static_assert(__has_virtual_destructor(NetCharacter_Active), "deleting destructor emitted with vtable");

// @func 0x003ae320
Unk_ProcessHandle sub_03ae320(void* snapshot)
{
    // Only the record and id are copied (32-bit id load in the image; pad_0c is not read).
    const Unk_ProcessHandle& src = field<Unk_ProcessHandle>(snapshot, 0x160);
    Unk_ProcessHandle h;
    h.m_pRec = src.m_pRec;
    h.m_id = src.m_id;
    return h;
}

// @func 0x003ae330 sym=_ZN17NetCharacter_IdleD2Ev
NetCharacter_Idle::~NetCharacter_Idle() = default;

// @func 0x003ae340 sym=_ZN17NetCharacter_IdleD0Ev
static_assert(__has_virtual_destructor(NetCharacter_Idle), "deleting destructor emitted with vtable");

// @func 0x003ae360
void NetCharacter_Idle::Enter()
{
    if (void* control = sub_07dcc00((NdGameObject*)m_pOwner))
    {
        if (auto* layer = sub_09fad80(control))
        {
            Unk_AnimFadeParams params;
            params.m_a0 = params.m_a4 = params.m_a8 = 0.0f;
            params.m_c8 = 1;
            params.m_hasApRef = params.m_c9_9 = 0;
            sub_09cd0d0(layer, 0x41c84248, &params);
        }
    }
    field_18 = field<I32>(g_15c2aa0, 0x10);
    sent = false;
}

// @func 0x003ae440
void NetCharacter_Idle::Update()
{
    Process* p = m_pOwner;
    I32 index = -1;
    float weight = 1.0f;
    sub_0390650(&field<U8>(p, 0x1030), &index, &weight);
    if (index != -1)
        dispatch<void>(p, 0x9f0);
    if (!sent)
    {
        const float* seconds = (const float*)LookupPointer(0x5a5c88df);
        float scale = sub_03ed940(g_15d5d40) == 3 ? 8.0f : 1.0f;
        if (seconds && I32(field<U32>(g_15c2aa0, 0x10) - field_18) > I32(scale * *seconds * 300.0f))
        {
            sub_03d9990(field<U32>(p, 0x1024));
            sent = true;
        }
    }
    sub_07e99a0((U8*)this);
}

// @func 0x003ae510 sym=_ZN20NetCharacter_NetMoveD2Ev
NetCharacter_NetMove::~NetCharacter_NetMove() = default;

// @func 0x003ae520 sym=_ZN20NetCharacter_NetMoveD0Ev
static_assert(__has_virtual_destructor(NetCharacter_NetMove), "deleting destructor emitted with vtable");

// @func 0x003ae540
void NetCharacter_NetMove::Enter()
{
    auto* p = (NdGameObject*)m_pOwner;
    void* control = sub_07dcc00(p);
    AnimLayer* layer = sub_09fa650(control, 0x7efa5a21);
    if (!layer)
        layer = sub_09fa6b0(control, 0x7efa5a21, 1, 15, &field<Unk_14eb448>(p, 0x1030));
    if (layer)
    {
        bool immediate = sub_0a7f280(p) == 0xab2104b9 || !sub_0a7f280(p);
        sub_09f5120(layer, 1.0f, immediate ? 0.0f : 0.2f, 1);
    }
    else
        RECON_ASSERT_FAIL("pNetLayer", kSource, "Enter", "", 1842);
    if (auto* base = sub_09fad80(control))
    {
        if (sub_09cd890(base) != 0x41c84248 && !dispatch<bool>(p, 0x6c8))
        {
            Unk_AnimFadeParams params;
            params.m_a0 = 0;
            params.m_a4 = params.m_a8 = 0.5f;
            params.m_c8 = 1;
            params.m_hasApRef = params.m_c9_9 = 0;
            sub_09cd0d0(base, 0x41c84248, &params);
        }
        sub_09f5120(base, 0.0f, 0.2f, 1);
    }
}

// @func 0x003ae720
void NetCharacter_NetMove::Update()
{
    auto* p = (NdGameObject*)m_pOwner;
    float x, y;
    if (Process* target = sub_0391f40(&field<U8>(p, 0x1030), &x, &y))
    {
        sendMoveEvent(target, 0x82ba9c1a, {0, 0, 6}, {field<U32>(p, 0x1024), 0, 3});
        dispatch<void>(target, 0x7a8, x, y);
        field<U32>(p, 0xc3a8) = 0;
    }
    updateMagnet(p);
    Unk_NetCharacterState::Update();
    if (auto* layer = sub_09f9d20(sub_07dcc00(p), 0x2dcf3713))
    {
        if (field<U32>(p, 0x5a0) != 11 && (!field<U32>(layer, 0x84) ||
            field<U32>(sub_09e1350(layer, 0), 0x68) != 0x7fb80cc8))
        {
            Unk_AnimSimplePlayParams params;
            params.m_08 = 0.1f;
            sub_09e1050(layer, 0x7fb80cc8, &params);
        }
        sub_09f5120(layer, 1.0f, 0.1f, 1);
    }
    if (field<U32>(p, 0x5a0) == 11)
    {
        auto* body = field<RigidBodyHandle>(p, 0xd8).ToBody();
        if (body && sub_0a6c2d0(body))
            sendMoveEvent(sub_0a6c2d0(body), 0xa3375591, {field<U32>(p, 0xa8), 0, 3}, {});
    }
}

// @func 0x003aea10 sym=_ZN19NetCharacter_ScriptD2Ev
NetCharacter_Script::~NetCharacter_Script() = default;

// @func 0x003aea20 sym=_ZN19NetCharacter_ScriptD0Ev
static_assert(__has_virtual_destructor(NetCharacter_Script), "deleting destructor emitted with vtable");

// @func 0x003aea40
void NetCharacter_Script::OnEvent(Unk_Event* event)
{
    auto* p = (NetCharacter*)m_pOwner;
    if (event->m_message == 0x0f4e6508)
        dispatch<void>(p, 0x9f0);
    else if (event->m_message != 0xca049840)
        Unk_ProcessStateObj::OnEvent(event);
    else if (event->m_numParams > 0)
    {
        void* data = Unk_AsBoxed(&event->m_params[0])->GetPointer();
        field<U32>(data, 0x50) = 0;
        auto& slot = field<signed char>(data, 0x49);
        slot = dispatch<I32>(field<void*>(p, 0xc3b8), 0x88, I32(slot));
        sub_03abd70(p, data);
    }
}

// @func 0x003aead0
void NetCharacter_Script::Enter()
{
    auto* p = (NdGameObject*)m_pOwner;
    void* control = sub_07dcc00(p);
    if (auto* layer = sub_09fa650(control, 0x7efa5a21))
        sub_09f5120(layer, 0.0f, field<float>(field<void*>(p, 0xc3b8), 0x5c), 1);
    if (auto* layer = sub_09f9d20(control, 0xd7d78739))
    {
        sub_09f5120(layer, 1.0f, 0.1f, 1);
        U32 anim = field<U32>(p, 0xc788);
        Unk_AnimSimplePlayParams params;
        sub_09e1050(layer, anim, &params);
    }
    field<SsAnimate*>(p, 0xc3b8)->sub_075fcd0();
    sub_03aecc0(this);
}

// @func 0x003aebf0
void NetCharacter_Script::Exit()
{
    auto* p = (NdGameObject*)m_pOwner;
    if (sub_0a7f1e0(p, 0xea3f5816) || sub_0a7f1e0(p, 0x87280dbf))
    {
        if (dispatch<bool>(field<void*>(p, 0xc3b8), 0x90))
            field<U8>(p, 0xcc10) |= 2;
    }
    else
    {
        if (auto* layer = sub_09fa650(sub_07dcc00(p), 0x7efa5a21))
            sub_09f5120(layer, 1.0f, 0.2f, 1);
        field<SsAnimate*>(p, 0xc3b8)->sub_075fea0();
    }
    if (auto* layer = sub_09f9d20(sub_07dcc00(p), 0xd7d78739))
        sub_09f5120(layer, 0.0f, 0.1f, 1);
    field<U32>(p, 0xc788) = 0;
}

// @func 0x003aecc0
void sub_03aecc0(Unk_ProcessStateObj* state)
{
    Process* p = state->m_pOwner;
    field<U32>(p, 0xc3a8) = 0;
    auto& active = field<U32>(p, 0xc3a0);
    active = dispatch<U32>(field<void*>(p, 0xc3b8), 0x88, active);
    for (U32 i = 0; i < 8; ++i)
    {
        auto* item = (ProcessWeaponBase*)resolve(p, 0xc300 + i * 16);
        if (!item)
            continue;
        if (i == active)
        {
            item->sub_07d5010(field<U32>(p, 0xc3a4) ? 0x61a48e01 : 0xe446a2ce);
            field<Locator>(item, 0x3f0) = Locator(_mm_setzero_ps(), _mm_setr_ps(0, 0, 0, 1));
        }
        else
        {
            field<Locator>(item, 0x3f0) = item->GetWeaponHolsterOffset();
            item->sub_07d5010(item->sub_06c2040());
        }
    }
    if (Process* child = resolve(p, 0xc2e0))
        sub_0a7f5b0(child);
}

// @func 0x003aeeb0 sym=_ZN21NetCharacter_NetMeleeD2Ev
NetCharacter_NetMelee::~NetCharacter_NetMelee() = default;

// @func 0x003aeec0 sym=_ZN21NetCharacter_NetMeleeD0Ev
static_assert(__has_virtual_destructor(NetCharacter_NetMelee), "deleting destructor emitted with vtable");

// @func 0x003aeee0
void NetCharacter_NetMelee::Enter()
{
    field_18[0] = 0;
    auto* p = (NdGameObject*)m_pOwner;
    if (auto* layer = sub_09fa650(sub_07dcc00(p), 0x7efa5a21))
        sub_09f5120(layer, 0.0f, 0.2f, 1);
    sub_0a7f5b0(resolve(p, 0xc2e0));
    auto& h = field<Unk_ProcessHandle>(p, 0xc2e0);
    h.m_pRec = nullptr;
    h.m_id = 0;
    field_18[0] = sub_05ed970(p);
}

// @func 0x003aefe0
void NetCharacter_NetMelee::Exit()
{
    auto* p = (NdGameObject*)m_pOwner;
    if (!sub_0a7f1e0(p, 0xea3f5816) && !sub_0a7f1e0(p, 0x43b18548) && resolve(p, 0xc380))
    {
        sub_04b9c70((ProcessCharacterSyncNew*)resolve(p, 0xc380), p);
        auto& h = field<Unk_ProcessHandle>(p, 0xc380);
        h.m_pRec = nullptr;
        h.m_id = 0;
    }
    if (auto* layer = sub_09f9d20(sub_07dcc00(p), 0xd7d78739))
        sub_09f5120(layer, 0.0f, 0.1f, 1);
}

// @func 0x003af180
void NetCharacter_NetMelee::Update()
{
    auto* p = (Character*)m_pOwner;
    if (resolve(p, 0xc380) && sub_05d4840(resolve(p, 0xc380), p))
    {
        updateMagnet(p);
        field_18[0] = sub_05ed970(p);
        Unk_NetCharacterState::Update();
    }
    else
        dispatch<void>(p, field_18[0] ? 0x648 : 0x9f0);
}

// @func 0x003af320 sym=_ZN21NetCharacter_FrontEndD2Ev
NetCharacter_FrontEnd::~NetCharacter_FrontEnd() = default;

// @func 0x003af330 sym=_ZN21NetCharacter_FrontEndD0Ev
static_assert(__has_virtual_destructor(NetCharacter_FrontEnd), "deleting destructor emitted with vtable");

// @func 0x003af350
void NetCharacter_FrontEnd::Enter()
{
    field_18[0] &= ~1;
    auto* p = (NdGameObject*)m_pOwner;
    sub_0a750c0(&field<I32>(p, 0xc2d8), 0.0f);
    U32 anim = field<U32>(p, 0xfd4);
    BoundFrame ref(field<BoundFrame>(p, 0xd0));
    RECON_ASSERT(sub_07dcc00(p), "pp.GetAnimControl()", kSource, "Enter", 2274);
    RECON_ASSERT(sub_09fad80(sub_07dcc00(p)), "pp.GetAnimControl()->GetBaseStateLayer()", kSource, "Enter", 2275);
    auto* layer = sub_09fad80(sub_07dcc00(p));
    Unk_AnimFadeParams params;
    params.m_a0 = params.m_a4 = params.m_a8 = 0.0f;
    params.m_c8 = 1;
    params.m_apRef = ref;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(layer, anim, &params);
}

// @func 0x003af4f0
void NetCharacter_FrontEnd::Exit()
{
    // [V] A single ret at 0x3af4f0.
}

// @func 0x003af500
void NetCharacter_FrontEnd::Update()
{
    auto* p = (NdGameObject*)m_pOwner;
    if (auto* player = GetPlayer(0))
    {
        if (auto* clip = sub_09f99e0(sub_07dcc00(player), 0x0b982685))
        {
            auto* data = sub_09fa7b0(sub_07dcc00(p));
            field<float>(data, 0x108) = sub_09d88f0(clip, 0x0b982685, 0.0f);
        }
    }
    if (!(field_18[0] & 1))
        field_18[0] = (field_18[0] & ~3) | 1;
    else if (float(field<I32>(p, 0xc2d8)) / 300.0f > 0 && sub_0a75110(&field<I32>(p, 0xc2d8)))
    {
        U32 anim = field<U32>(p, 0xfd8);
        BoundFrame ref(field<BoundFrame>(p, 0xd0));
        RequestTransitionByFinalState(sub_09fad80(sub_07dcc00(p)), anim, &ref, nullptr);
        field_18[0] |= 2;
    }
    Unk_NetCharacterState::Update();
}

// @func 0x003af610
void sub_03af610(NetCharacter* p)
{
    sub_04677c0(p);
    field<void**>(p, 0) = vt_14b04a8 + 2;
    field<U32>(p, 0x1020) = 0;
    field<void**>(p, 0x1030) = vt_14b0218 + 2;
    field<U64>(p, 0x1098) = 0;
    field<U32>(p, 0x10a0) = 0;
    field<U64>(p, 0x10a8) = 0;
    field<U32>(p, 0x10b0) = 0;
    field<U32>(p, 0x10f8) = 0;
    for (int i = 0; i < 6; ++i)
        sub_0407800(&field<U8>(p, 0x1110 + i * 0x1d20));
    sub_00954f0(&field<U8>(p, 0xbfd8));
    sub_038ed60(&field<U8>(p, 0x1030));
    __builtin_memset(&field<U8>(p, 0x10b8), 0, 64);
    sub_07edb40(&field<U8>(p, 0xc200));
    sub_09c7ec0(&field<U8>(p, 0xc208));
    field<U64>(p, 0xc228) = 0;
    sub_04d4e60(&field<U8>(p, 0xc240));
    __builtin_memset(&field<U8>(p, 0xc2cc), 0, 16);
    for (int i = 0; i < 12; ++i)
    {
        auto& handle = field<Unk_ProcessHandle>(p, 0xc2e0 + i * 16);
        handle.m_pRec = nullptr;
        handle.m_id = 0;
    }
    new (&field<U8>(p, 0xc3e0)) BoundFrame;
    for (int i = 0; i < 3; ++i)
        sub_0936f00(&field<Unk_CastJob>(p, 0xc4d0 + i * 0xe0));
    sub_05af170(&field<Unk_05afd30>(p, 0xc7a0));
    for (int i = 0; i < 8; ++i)
        field<U32>(p, 0xcb18 + 8 * i) = 0;
    field<U64>(p, 0xcb5c) = 0;
    sub_07ada70(&field<U8>(p, 0xcb70));
    field<void**>(p, 0xcb70) = vt_14a26e8 + 2;
    sub_04e0a70(&field<U8>(p, 0xcbe0));
}

U32 g_15c1fa0;
Unk_TypeRecord g_15c1fa8, g_15c2038, g_15c20c8, g_15c2158, g_15c21e8;
alignas(Unk_TypeRecord) U8 g_15c2338[sizeof(Unk_TypeRecord)];

static inline void registerType(Unk_TypeRecord* record, const char* name, const char* parent,
                                Unk_TypeCreateFn factory, I64 size)
{
    U32 id = StringToStringId(name, true);
    U32 base = StringToStringId(parent, true);
    sub_0beb8e0(record, (void*)name, id, factory, size, base);
    __cxa_atexit((void (*)(void*))sub_0bebaa0, record, g_1520448);
}

// @func 0x003af900 sym=_Z11sub_03af900v
__attribute__((constructor)) void sub_03af900()
{
    g_15c1fa0 = 0;
    registerType(&g_15c1fa8, "AnimSyncTopInfo", "AnimTopInfo", sub_03a8130, 0x50);
    registerType(&g_15c2038, "AnimNetPlayerInfo", "AnimActorInfo", sub_03a8150, 0x70);
    registerType(&g_15c20c8, "AnimNetPlayerTopInfo", "AnimSyncTopInfo", sub_03a8170, 0x110);
    registerType(&g_15c2158, "AnimNetPlayerInstanceInfo", "AnimInstanceInfo", sub_03a8190, 0x10);
    registerType(&g_15c21e8, "NetCharacterSnapshot", "CharacterSnapshot", sub_03a8560, 0x170);
    sub_001b9a0(&g_15c2278, "NetCharacter", "Active", sub_03adaa0, StringToStringId("Active", true), 6);
    sub_001b9a0(&g_15c2298, "NetCharacter", "Idle", sub_03adae0, StringToStringId("Idle", true), 6);
    sub_001b9a0(&g_15c22b8, "NetCharacter", "NetMove", sub_03adb30, StringToStringId("NetMove", true), 6);
    sub_001b9a0(&g_15c22d8, "NetCharacter", "Script", sub_03adb70, StringToStringId("Script", true), 4);
    sub_001b9a0(&g_15c22f8, "NetCharacter", "NetMelee", sub_03adc00, StringToStringId("NetMelee", true), 5);
    sub_001b9a0(&g_15c2318, "NetCharacter", "FrontEnd", sub_03ade60, StringToStringId("FrontEnd", true), 6);
    registerType((Unk_TypeRecord*)g_15c2338, "NetCharacter", "PlayerBase", sub_03adea0, 0x200000);
}
