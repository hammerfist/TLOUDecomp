// c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/nearby-object-searcher.cpp
// TU 510, 0x4e3c10..0x4e96aa, 39 functions. Owner player8.
// INFERRED: offset views and virtual prototypes in player-edge.h.
#include "unk/player-edge.h"

using namespace EdgeDetail;

#define PLAYER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/nearby-object-searcher.cpp"

// @func 0x0004e3c10
void sub_04e3c10(void*)
{
    sub_04e9340(g_15eb1b0);
}

// @func 0x0004e3c20
void sub_04e3c20(EdgeDetail::NearbyCandidate* candidate, Process* obj, int priority, void* jobs, U32 index)
{
    Unk_ProcessHandleRec* const handleRec = obj ? obj->m_pHandle : nullptr;
    const U32 handleId = obj ? obj->field_8c : 0;
    candidate->rec = handleRec;
    candidate->id = handleId;
    candidate->job = index;
    for (U32 bank = 0; bank != 2; ++bank) {
        auto* job = &field<Unk_CastJob>(jobs, (candidate->job + 32*bank)*0xd0);
        if (sub_0937210(job)) slot<void>(job, 0x20);
    }
    candidate->visible = false;
    candidate->priority = priority;
    candidate->point.m = _mm_setzero_ps();
}

// @func 0x0004e3cc0
void sub_04e3cc0(EdgeDetail::NearbyCandidate* candidate, Process* obj, int priority)
{
    Unk_ProcessHandleRec* const handleRec = obj ? obj->m_pHandle : nullptr;
    const U32 handleId = obj ? obj->field_8c : 0;
    candidate->rec = handleRec;
    candidate->id = handleId;
    candidate->job = ~0u;
    candidate->visible = true;
    candidate->priority = priority;
    candidate->point.m = _mm_setzero_ps();
}

// @func 0x0004e3d00 sym=_Z11sub_04e3d00PKN10EdgeDetail15NearbyCandidateEPK7Locatorif
bool sub_04e3d00(const EdgeDetail::NearbyCandidate* candidate, const Locator* loc, I32 screen, float range)
{
    auto* p = GetPlayer(screen);
    if (!p) return false;
    auto* obj = candidate->resolve();
    if (!obj) return false;
    bool disabled = field<U8>(&g_1642b90, 0x40 + screen);
    Unk_Vec4 dir(forward(loc->m_rot.m)), start(loc->m_pos);
    auto* block = sub_06aeb40(g_160fe48, &start, &dir, 1.5f);
    auto* ctrl = interaction(obj);
    auto point = ctrl->vf_78(obj, p->m_pHandle, p->field_8c, 0);
    bool facing = inView(*loc,point.m);
    Unk_InteractRadii bounds;
    ctrl->vf_50(&bounds, obj, p, slot<bool>(field<void*>(p,0x1138),0x68));
    if (field<U32>(obj,0x30) == 0x310f465e &&
        (slot<bool>(field<void*>(p,0x1088),0x2f8) || slot<bool>(field<void*>(p,0x1088),0x318)))
        return false;
    auto delta = _mm_sub_ps(point.m,loc->m_pos.m);
    float distance = length(_mm_blend_ps(delta,_mm_setzero_ps(),2));
    if (bounds.m_c > range && bounds.m_c > 0)
        sub_0bedd70("WARNING: interactable '%s': radius (%g) is larger than object collection radius (%g)\n",
                    obj->vf_30(), bounds.m_c, range);
    if (bounds.m_c > 0) range = __builtin_fminf(range,bounds.m_c);
    if (!(distance < range && y(delta) > bounds.m_a && y(delta) < bounds.m_b)) return false;
    auto notify = [&](U32 id) {
        Unk_BoxedValue result, args[4]{};
        sub_0a71ca0(&result, p->m_pHandle, p->field_8c, id, obj->m_pHandle, obj->field_8c,
                    args, args+1, args+2, args+3);
    };
    notify(0xfbc097f8);
    if (facing) notify(0xc71c4f4a);
    return !disabled && !block;
}

// @func 0x0004e42f0
void sub_04e42f0(const EdgeDetail::NearbyCandidate* candidate, U32 screen, Unk_CastProbe90* probes, Unk_CastProbe90* direct, float size)
{
    RECON_ASSERT(candidate->job != ~0u, "m_jobIndex != kNoProbes", PLAYER_FILE, "PopulateProbes", 0x138);
    auto* obj = candidate->resolve();
    RECON_ASSERT(obj, "pGo", PLAYER_FILE, "PopulateProbes", 0x13b);
    auto* ctrl = interaction(obj);
    RECON_ASSERTF(ctrl, "pInteractCtrl", PLAYER_FILE, "PopulateProbes", 0x13e,
                  "Game object '%s' has no InteractControl, and yet it was found by the nearby object searcher!\n", obj->vf_30());
    auto* p = GetPlayer(screen);
    auto point = ctrl->vf_78(obj, p ? p->m_pHandle : nullptr, p ? p->field_8c : 0, 0);
    auto camera = sub_074a020(screen);
    Unk_Vec4 from(_mm_add_ps(camera.m_pos.m, scale(forward(camera.m_rot.m),field<float>(g_181a770,0x20))));
    Unk_Vec4 to(_mm_add_ps(point.m, _mm_setr_ps(0,0.05f,0,0.05f)));
    if (from.m[1] < to.m[1] && ctrl->sub_07af1e0())
        from.m[1] = __builtin_fminf(from.m[1]+ctrl->sub_07af220(),to.m[1]);
    auto setup = [](Unk_CastProbe90& probe, __m128 start, __m128 delta, float radius) {
        probe.m_start.m = start;
        probe.m_dir.m = delta;
        probe.m_radius = radius;
        probe.field_30 = -1.f;
    };
    auto shorten = [](__m128 v) { return _mm_sub_ps(v,scale(unit(v),0.05f)); };
    auto side = [](__m128 v) { return unit(ikCross(_mm_setr_ps(0,1,0,0),v)); };
    auto delta = _mm_sub_ps(to.m,from.m);
    setup(probes[0], from.m, shorten(delta), 0.015f);
    setup(*direct, from.m, probes[0].m_dir.m, 0.015f);
    float radius = 0.015f, width = size*0.2f;
    if (obj && p && slot<bool>(obj,0x570,p,&from,&to)) {
        delta = _mm_sub_ps(to.m,from.m);
        radius = 0.4f;
        width = 0;
    }
    auto half = scale(delta,0.5f);
    auto mid = _mm_add_ps(from.m,half);
    for (int i = 0; i != 2; ++i) {
        auto shift = scale(side(delta),width*(i+1));
        auto* pair = probes + 1 + i*4;
        setup(pair[0],from.m,_mm_add_ps(half,shift),radius);
        setup(pair[1],from.m,_mm_sub_ps(half,shift),radius);
        auto a = _mm_add_ps(mid,shift);
        auto b = _mm_sub_ps(mid,shift);
        setup(pair[2],a,shorten(_mm_sub_ps(to.m,a)),radius);
        setup(pair[3],b,shorten(_mm_sub_ps(to.m,b)),radius);
    }
}

// @func 0x0004e4a90
U16 sub_04e4a90(const void* traces, U32 count)
{
    for (U32 i = 0; i != count; ++i) {
        auto v = field<Unk_Vec4>(traces, 0x90*i + 0x10).m;
        if (dot(v,v) == 0.f) return 0x10;
    }
    return 0;
}

// @func 0x0004e4b00
void sub_04e4b00(EdgeDetail::NearbyCandidate* candidate, U32 screen, void* jobs, float scale)
{
    if (candidate->job == ~0u || !candidate->resolve()) return;
    auto* a = &field<Unk_CastJob>(jobs, candidate->job * 0xd0);
    auto* b = &field<Unk_CastJob>(jobs, (candidate->job + 32) * 0xd0);
    if (sub_0937210(a)) slot<void>(a,0x20);
    if (sub_0937210(b)) slot<void>(b,0x20);
    Unk_CastProbe90 probes[9]{}, direct{};
    sub_04e42f0(candidate,screen,probes,&direct,scale);
    slot<void>(a,0x10,9,6,U32(sub_04e4a90(probes,9)),8,0);
    auto filter = sub_04e51c0(candidate);
    Unk_ProbeFilter28 mainFilter;
    __builtin_memcpy(&mainFilter, &filter, sizeof(filter));
    sub_0929d40("",0,"");
    sub_092a4f0(a,probes,9,&mainFilter,0,1);
    slot<void>(b,0x10,1,1,U32(sub_04e4a90(&direct,1)),8,0);
    sub_0929d40("",0,"");
    Unk_ProbeFilter28 directFilter{0x20};
    sub_092a4f0(b,&direct,1,&directFilter,0,1);
}

// @func 0x0004e51c0
Unk_FeatureFilter sub_04e51c0(const EdgeDetail::NearbyCandidate* candidate)
{
    auto* obj = candidate->resolve();
    RECON_ASSERT(obj, "pGameObj", PLAYER_FILE, "GetFilter", 0x67);
    auto* body = slot<void*>(obj, 0x138);
    auto* data = body ? field<void*>(body, 0x60) : nullptr;
    auto* owner = data ? Unk_ProcessFromHandle(field<Unk_ProcessHandleRec*>(data,0x30), field<U32>(data,0x38)) : nullptr;
    auto* openable = owner ? sub_02bd300(owner) : nullptr;
    auto filter = makeFilter(0x10001a, obj);
    if (!openable || !slot<bool>(openable, 0x6b0)) filter.field_08 = 0x20000000;
    return filter;
}

// @func 0x0004e5390
void sub_04e5390(EdgeDetail::NearbyCandidate* candidate, U32 screen, void* jobs, float scale)
{
    if (candidate->job == ~0u) return;
    auto* obj = candidate->resolve();
    if (!obj) return;
    Unk_CastProbe90 probes[9]{}, direct{};
    sub_04e42f0(candidate,screen,probes,&direct,scale);
    auto* a = &field<Unk_CastJob>(jobs, candidate->job * 0xd0);
    candidate->visible = false;
    if (!sub_0937210(a)) return;
    auto* b = &field<Unk_CastJob>(jobs, (candidate->job + 32) * 0xd0);
    sub_092a5c0(a,probes,9);
    sub_092a5c0(b,&direct,1);
    candidate->flags[0] = direct.field_30 >= 0;
    if (field<U32>(obj,0x30) != 0x310f465e && probes[0].field_30 < 0) candidate->visible = true;
    for (int i = 1; i < 9; i += 4) {
        for (int j = i; j < i+2; ++j)
            if (probes[j].field_30 < 0 && probes[j+2].field_30 < 0) candidate->visible = true;
    }
}

// @func 0x0004e57c0
float sub_04e57c0(const EdgeDetail::NearbyCandidate* candidate, const Locator*, U32 screen, bool ignoreVisibility)
{
    auto* obj = candidate->resolve();
    RECON_ASSERT(obj, "pGo", PLAYER_FILE, "CalcCost", 0x25b);
    auto* ctrl = interaction(obj);
    RECON_ASSERTF(ctrl, "pInteractCtrl", PLAYER_FILE, "CalcCost", 0x25e,
                  "Game object '%s' has no InteractControl, and yet it was found by the nearby object searcher!\n", obj->vf_30());
    if (!ignoreVisibility && !candidate->visible) return __FLT_MAX__;
    auto* p = GetPlayer(screen);
    auto status = ctrl->GetAvailability(obj, p ? p->m_pHandle : nullptr, p ? p->field_8c : 0);
    if (status == -1 || (status == 1 && !candidate->visible)) return __FLT_MAX__;
    auto weight = ctrl->vf_58(obj, p);
    return weight[0] * weight[1] + (status == 0 ? 1000.f : 0.f);
}

// @func 0x0004e59b0
bool sub_04e59b0(const void* search)
{
    return field<bool>(search, 0x28);
}

// @func 0x0004e59c0 sym=_Z11sub_04e59c0PKN10EdgeDetail15NearbyCandidateEP9Character
bool sub_04e59c0(const EdgeDetail::NearbyCandidate* candidate, Character* p)
{
    auto loc = field<BoundFrame>(p,0xd0).GetLocatorWs();
    auto* obj = candidate->resolve();
    if (!obj) return false;
    auto& frame = field<BoundFrame>(obj,0xd0);
    auto point = frame.GetLocatorWs().m_pos;
    if (auto* ctrl = interaction(obj)) {
        point = ctrl->vf_78(obj, p ? p->m_pHandle : nullptr, p ? p->field_8c : 0, 0);
    } else if (p) {
        auto base = frame.GetLocatorWs();
        auto getPoint = [&]() -> Unk_Vec4 {
            if (field<U32>(obj,0x30) == 0x9df97f47) return frame.GetLocatorWs().m_pos;
            auto drawPoint = [](Process* owner) { return field<Unk_Vec4>(sub_0acf4e0(sub_07e0050(owner)),0); };
            if (isKind(obj,g_1569448) || isKind(obj,field<Unk_TypeRecord>(g_156feb0,0))) return drawPoint(obj);
            auto* pickup = sub_02c0810(obj);
            if (!pickup) return base.m_pos;
            U32 id = field<U32>(pickup,0x504);
            if (id != 0x62375c4c && id != 0x0db3f69d) return base.m_pos;
            auto bound = field<BoundFrame>(pickup,0xd0);
            if (!bound.IsValid() || !bound.m_handle.ToBody()) return base.m_pos;
            auto* attachment = sub_07d3a90(sub_0a6c2d0(bound.m_handle.ToBody()));
            if (!attachment) return base.m_pos;
            auto owner = [&]() { return Unk_ProcessFromHandle(field<Unk_ProcessHandleRec*>(attachment,0x3e0),
                                                              field<U32>(attachment,0x3e8)); };
            if (!owner() || !isKind(owner(),g_1645530)) return base.m_pos;
            return drawPoint(owner());
        };
        point = getPoint();
    }
    return inView(loc, point.m);
}

// @func 0x0004e6040
void sub_04e6040(EdgeDetail::NearbySearch* search)
{
    search->count = 0;
    search->scale = 1.f;
    search->loc.m_rot.m = _mm_setr_ps(0,0,0,1);
    search->loc.m_pos.m = _mm_setzero_ps();
    search->field_3a68 = 0;
    search->selected = nullptr;
    search->selectedId = 0;
}

// @func 0x0004e6090 sym=_Z11sub_04e6090PN10EdgeDetail12NearbySearchEPK7LocatorbbPKvjf
void sub_04e6090(EdgeDetail::NearbySearch* search, const Locator* loc, bool special, bool, const void* filter, U32 count, float scale)
{
    struct Query { Unk_Vec4 center; float radius; float height; };
    const U32 types[] = {
        0xc45de637,0x129e4c10,0x9df97f47,0x310f465e,0x738bd683,0x683456b5,0x5a749586,0xc7730e56,
        0x262e333b,0xff2c169f,0xe5a6aca8,0x5904944a,0x0c8e0c46,0x7b10e2e3,0xf790f48c,0xac6f8fdd,
        0x728ba795,0xb6fad87b,0xf2c86c22
    };
    float range = scale * g_152026c;
    Query query{_mm_add_ps(loc->m_pos.m,_mm_setr_ps(0,2,0,2)), __builtin_fabsf(range), 3.f};
    Process* objects[32];
    int n = sub_07d9ab0(&query,types,19,objects,32);
    auto* p = GetPlayer(search->screen);
    for (int i = 0; i < n; ++i) {
        auto* obj = objects[i];
        if (obj && slot<bool>(obj,0x498)) sub_07e64b0(obj);
    }
    auto available = [p](NdInteractControl* ctrl, Process* obj) {
        return ctrl->GetAvailability(obj,p ? p->m_pHandle : nullptr,p ? p->field_8c : 0);
    };
    auto insert = [&](NdInteractControl* ctrl, Process* obj, int priority, bool nearby) {
        auto& candidate = search->candidates[search->count];
        if (ctrl->sub_07ad8a0()) {
            sub_04e3cc0(&candidate,obj,priority);
        } else {
            sub_04e3c20(&candidate,obj,priority,search->jobs,search->count);
            if (nearby) {
                auto copy = *loc;
                if (!sub_04e3d00(&candidate,&copy,search->screen,range)) {
                    sub_04e3cc0(&candidate,nullptr,-1);
                    return;
                }
            }
        }
        candidate.flags[1] = nearby;
        ++search->count;
    };
    search->count = 0;
    for (int i = 0; i < n && search->count < 32; ++i) {
        auto* obj = objects[i];
        if (!obj) continue;
        auto* ctrl = interaction(obj);
        if (!ctrl || obj == Unk_ProcessFromHandle(static_cast<Unk_ProcessHandleRec*>(const_cast<void*>(filter)), count))
            continue;
        if (!special && field<U32>(obj,0x30) == 0x310f465e) continue;
        if (!ctrl->sub_07ac190()) continue;
        if (search->flag && field<U32>(obj,0x30) != 0x67a82b28) continue;
        int priority = available(ctrl,obj);
        if (priority == -1) continue;
        Unk_Vec4 points[16];
        int num = slot<int>(ctrl,0x40,obj,points,4,loc);
        if (!num) {
            points[0].m = _mm_setzero_ps();
            num = 1;
        }
        for (int j = 0; j < num && search->count < 32; ++j) {
            search->candidates[search->count].point = points[j];
            insert(ctrl,obj,priority,true);
        }
    }
    n = sub_07ad410(p,32,objects);
    for (int i = 0; i < n && search->count < 32; ++i) {
        auto* obj = objects[i];
        if (!obj) continue;
        auto* ctrl = interaction(obj);
        if (!ctrl || ctrl->sub_07ac190()) continue;
        int priority = available(ctrl,obj);
        if (priority != -1) insert(ctrl,obj,priority,false);
    }
}

// @func 0x0004e68d0
void sub_04e68d0(void*)
{

}

// @func 0x0004e68e0
int sub_04e68e0(EdgeDetail::NearbySearch* search, const Locator* loc, bool ignoreVisibility)
{
    int best = -1;
    int bestPriority = -1;
    float bestCost = __FLT_MAX__;
    for (int i = 0; i < search->count; ++i) {
        auto& candidate = search->candidates[i];
        int priority = candidate.priority;
        auto copy = *loc;
        float cost = sub_04e57c0(&candidate, &copy, search->screen, ignoreVisibility);
        if ((priority > bestPriority || (priority == bestPriority && cost < bestCost)) && cost < __FLT_MAX__) {
            best = i;
            bestCost = cost;
            bestPriority = priority;
        }
    }
    return best;
}

// @func 0x0004e69c0
void sub_04e69c0(EdgeDetail::NearbySearch* search)
{
    for (int i = search->count - 1; i >= 0; --i) {
        auto& item = search->candidates[i];
        if (item.resolve()) continue;
        if (search->count > 1) item = search->candidates[search->count - 1];
        --search->count;
    }
}

// @func 0x0004e6d50
bool sub_04e6d50(Process* obj, U32 screen)
{
    if (!obj || !g_15dee08[0x32]) return false;
    auto* pickup = sub_02c0810(obj);
    return pickup && field<U8>(pickup, 0x50e) && slot<bool>(pickup, 0x698, GetPlayer(screen));
}

// @func 0x0004e7090
void sub_04e7090(EdgeDetail::NearbySearch* search)
{
    for (int i = 0; i < search->count; ++i) {
        auto* obj = search->candidates[i].resolve();
        if (!sub_04e6d50(obj, search->screen)) continue;
        auto* ctrl = interaction(obj);
        if (!ctrl->vf_e8()) ctrl->vf_28(obj, GetPlayer(search->screen), false, false);
        Unk_BoxedValue args[4]{};
        args[0].m_value = field<U32>(obj,0xa8);
        args[0].m_type = 3;
        sub_0777390(&g_1642b90, 0x9395776b, args, args+1, args+2, args+3);
    }
}

// @func 0x0004e8860
void sub_04e8860(uint64_t arg)
{
    sub_04e8960(reinterpret_cast<NearbySearch*>(arg));
}

// @func 0x0004e8870
void sub_04e8870(EdgeDetail::NearbySearch* search)
{
    RECON_ASSERT(!search->pending, "!m_pKickJobCounter", PLAYER_FILE, "KickKickJob", 0x5d4);
    Unk_JobDesc desc;
    desc.field_00 = sub_04e8860;
    desc.field_08 = reinterpret_cast<uint64_t>(search);
    // field_10..field_38 are cleared as one 0x30-byte block before the flags are set.
    __builtin_memset(desc.field_10, 0, sizeof(desc.field_10) + sizeof(desc.field_38));
    desc.field_38 = 0x10;
    sub_0c6ad30(&desc, 1, &search->pending, "", 0, "", 3, 0x3f);
}

// @func 0x0004e8930
void sub_04e8930(EdgeDetail::NearbySearch* search)
{
    if (!search->pending) return;
    sub_0c6b090(search->pending, 0, 0);
    search->pending = nullptr;
}

// @func 0x0004e8960
void sub_04e8960(EdgeDetail::NearbySearch* search)
{
    sub_04e69c0(search);
    if (!GetPlayer(search->screen)) return;
    auto loc = field<BoundFrame>(GetPlayer(search->screen), 0xd0).GetLocatorWs();
    search->loc = loc;
    sub_04e6090(search, &loc, search->special, false, search->filter, search->filterCount, search->scale);
    for (int i = 0; i < search->count; ++i)
        sub_04e4b00(&search->candidates[i], search->screen, search->jobs, search->scale);
}

// @func 0x0004e8a50
void sub_04e8a50(I32 screen)
{
    auto& search = g_15eb1b0[screen];
    search.screen = screen;
    sub_04e8870(&search);
}

// @func 0x0004e8b30
void sub_04e8b30(I32 screen)
{
    sub_04e8930(&g_15eb1b0[screen]);
}

// The upstream entry point discards AL. RideHorse::Update uses it at 0x4cc273.
// Keep the two early false returns and forward the selection result.
bool Unk_RunNearbySearch(Unk_NearbySearchRequest* request)
{
    I32 screen = field<I32>(request,0);
    auto* p = GetPlayer(screen);
    g_15f5110[0xbb] = 0;
    if (!p || sub_04a5810(p)) return false;
    bool command = sub_07be4e0(joy(p), 0x187bb094, false);
    auto& search = g_15eb1b0[screen];
    search.screen = screen;
    return sub_04e7530(&search, request, command);
}

// @func 0x0004e8b80
void sub_04e8b80(Unk_NearbySearchRequest* request)
{
    Unk_RunNearbySearch(request);
}

// @func 0x0004e8c10
Process* sub_04e8c10(I32 screen)
{
    auto& search = g_15eb1b0[screen];
    return Unk_ProcessFromHandle(search.selected, search.selectedId);
}

// @func 0x0004e8cb0
void sub_04e8cb0(I32 screen)
{
    g_15f5110[0xbb] = 0;
    sub_04e6040(&g_15eb1b0[screen]);
}

// @func 0x0004e8d30
void sub_04e8d30(EdgeDetail::NearbySearch* search)
{
    for (auto& item : search->candidates) {
        item.rec = nullptr;
        item.id = 0;
    }
    for (int i = 0; i != 64; ++i) sub_0936f00(&field<Unk_CastJob>(search->jobs, i*0xd0));
    search->filter = nullptr;
    search->filterCount = 0;
    search->pending = nullptr;
    sub_04e6040(search);
}

// @func 0x0004e9340
void sub_04e9340(EdgeDetail::NearbySearch* search)
{
    for (int i = 63; i >= 0; --i)
        field<ICollCastJob>(search->jobs, i*0xd0).ICollCastJob::~ICollCastJob();
}

// @func 0x0004e9660
void sub_04e9660()
{
    g_15eb1a0 = 0;
    sub_04e8d30(g_15eb1b0);
    __cxa_atexit(sub_04e3c10, nullptr, g_1520448);
    sub_0002570(&g_15eec30, "KickJob", sub_04e8860);
}

// Additional reconstruction by player8.
#include "unk/player-tu0510-more.h"
#include "unk/game-net.h"
#include "unk/sfx-process.h"
bool sub_0bebb00(const Unk_TypeRecord*, U32);
void* sub_06c0f40(void*);
U32 sub_06c0f30(const void*);
void* sub_06bf0a0(U32);
bool sub_04a4ba0(Character*);
void sub_04a4b80(Character*);
namespace {
bool hasType(Process* obj,U32 id)
{
    return sub_0bebb00(static_cast<const Unk_TypeRecord*>(obj->field_38),id);
}
void nearbyEvent(Process* obj,U32 id = 0x9395776b)
{
    Unk_BoxedValue args[4]{};
    args[0].m_value = field<U32>(obj,0xa8);
    args[0].m_type = 3;
    sub_0777390(&g_1642b90,id,args,args+1,args+2,args+3);
}
void nearbyMessage(Character* p,Process* obj,U32 id)
{
    Unk_BoxedValue ret,args[4]{};
    sub_0a71ca0(&ret,p ? p->m_pHandle : nullptr,p ? p->field_8c : 0,id,
                obj ? obj->m_pHandle : nullptr,obj ? obj->field_8c : 0,args,args+1,args+2,args+3);
}
void setTarget(Character* p,Process* obj)
{
    slot<void>(field<void*>(p,0x1170),0x270,obj);
    if (auto* ctrl = field<void*>(p,0x1158)) slot<void>(ctrl,0x78,obj);
}
}

// @func 0x0004e6af0
bool sub_04e6af0(Process* obj)
{
    if (!obj) return false;
    if (!hasType(obj,0x262e333b)) return hasType(obj,0xc45de637);
    if (sub_0a7f180(obj,0x8eb432dc)) return false;
    return sub_06be9d0(field<U32>(obj,0x500))->m_slotKind != 3;
}

// @func 0x0004e6b60
bool sub_04e6b60(Process* obj)
{
    return obj && hasType(obj,0xc45de637) && sub_06c0f40(obj);
}

// @func 0x0004e6ba0
U32 sub_04e6ba0(Process* obj)
{
    if (!obj) return 0;
    bool direct = hasType(obj,0xc45de637);
    U32 type = field<U32>(obj,0x30);
    auto* player = GetPlayer(0);
    if (!player || (!direct && type != 0x262e333b)) return 0;
    U32 id = direct ? sub_06c0f30(obj) : field<U32>(obj,0x500);
    auto* other = slot<void*>(field<void*>(player,0x1088),0x118,id);
    if (other && field<U16>(obj,direct ? 0x710 : 0x506) != field<U16>(other,0x710))
        return 0;
    return id;
}

// @func 0x0004e6c70
U32 sub_04e6c70(U32 id)
{
    auto* p = GetPlayer(0);
    if (!p) return 0;
    auto inventory = [p]() { return field<void*>(p,0x1088); };
    if (!slot<void*>(inventory(),0x420,id)) return 0;
    I32 index = slot<I32>(inventory(),0x1e0,id,true);
    if (index == 5 || index == 6) return 0;
    auto* current = slot<void*>(inventory(),0x108,index);
    if (!current || (field<U8>(current,0x748)&0x10)) return 0;
    if (index != 4 && sub_06c0f30(current)==id) return 0;
    bool upgraded = field<U16>(current,0x710)!=0;
    U32 name = sub_06c0f30(current);
    return upgraded ? sub_0be8610(name,"-upgraded",true) : name;
}

// @func 0x0004e6dc0
bool sub_04e6dc0(Process* obj, U32 screen)
{
    if (!obj) return false;
    U32 type = field<U32>(obj,0x30);
    if (g_15dee08[0x32] && type == 0x5904944a) return true;
    auto* p = GetPlayer(screen);
    if (!p) return false;
    U32 id = 0;
    if (type == 0x262e333b) id = field<U32>(obj,0x500);
    else if (type == 0x9df97f47) id = sub_06c0f30(obj);
    auto* entry = slot<void*>(field<void*>(p,0x1088),0x420,id);
    return entry && field<bool>(entry,0x28) && sub_06bf0a0(id);
}

// @func 0x0004e6e70
void sub_04e6e70(EdgeDetail::NearbySearch* search)
{
    for (I32 i = 0; i < search->count; ++i) {
        auto* obj = search->candidates[i].resolve();
        if (!sub_04e6dc0(obj,search->screen)) continue;
        auto* ctrl = interaction(obj);
        if (!ctrl->vf_e8()) ctrl->vf_28(obj,GetPlayer(search->screen),false,false);
        nearbyEvent(obj);
    }
}

// @func 0x0004e7280
void sub_04e7280(EdgeDetail::NearbySearch* search, const Locator* loc, bool ignoreVisibility, Process* primary)
{
    for (I32 i = 0; i < search->count; ++i) {
        auto& candidate = search->candidates[i];
        auto* obj = candidate.resolve();
        auto* ctrl = interaction(obj);
        if (!obj || sub_04e6af0(obj) || !hasType(obj,0x5a749586)) continue;
        Locator copy = *loc;
        int priority = candidate.priority;
        float cost = sub_04e57c0(&candidate,&copy,search->screen,ignoreVisibility);
        if (priority != 1 || !(cost < __FLT_MAX__)) continue;
        if (!ctrl->vf_e8()) ctrl->vf_28(obj,GetPlayer(search->screen),false,false);
        if (obj != primary) nearbyEvent(obj);
    }
}

// @func 0x0004e7530
bool sub_04e7530(void* self, Unk_NearbySearchRequest* request, bool command)
{
    auto* search = static_cast<NearbySearch*>(self);
    sub_04e69c0(search);
    for (I32 i = 0; i < search->count; ++i)
        sub_04e5390(&search->candidates[i],search->screen,search->jobs,request->m_28);

    auto* p = GetPlayer(search->screen);
    // 0x2c and 0x30 each contain independent bytes in this caller.
    bool hidePrompt = field<bool>(request,0x2c);
    bool allowGroup = field<bool>(request,0x2d);
    bool suppressed = field<bool>(request,0x2e);
    bool mounted = field<bool>(request,0x30);
    bool ignoreVisibility = field<bool>(request,0x31);
    if (request->m_10 && !suppressed) {
        for (I32 i = 0; i < search->count; ++i) {
            auto& candidate = search->candidates[i];
            nearbyMessage(p,candidate.resolve(),0x0ecd1da2);
            if (sub_04e59c0(&candidate,p))
                nearbyMessage(p,candidate.resolve(),0xf6e272f8);
        }
    }

    auto* obj = Unk_ProcessFromHandle(search->selected,search->selectedId);
    I32 index = sub_04e68e0(search,request->m_08,ignoreVisibility);
    bool retained = false;
    auto availability = [&p,&obj](NdInteractControl* ctrl) {
        return ctrl->GetAvailability(obj,p ? p->m_pHandle : nullptr,p ? p->field_8c : 0);
    };
    if (index >= 0) {
        obj = search->candidates[index].resolve();
        Unk_ProcessHandleRec* const handleRec = obj ? obj->m_pHandle : nullptr;
        const U32 handleId = obj ? obj->field_8c : 0;
        search->selected = handleRec;
        search->selectedId = handleId;
        search->field_3a68 = g_156a480->field_a0;
    } else {
        auto* ctrl = obj ? interaction(obj) : nullptr;
        retained = ctrl && availability(ctrl) != -1 &&
                   I32(g_156a480->field_a0 - search->field_3a68) < 150;
        if (!retained) {
            obj = nullptr;
            search->selected = nullptr;
            search->selectedId = 0;
        }
    }
    if (obj && mounted && !hasType(obj,0x45419064)) {
        obj = nullptr;
        index = -1;
    }
    setTarget(p,nullptr);
    if (!obj) {
        field<bool>(p,0x106c) = false;
    } else {
        bool disabled = field<bool>(&g_1642b90,0x40+search->screen);
        Unk_Vec4 dir = forward(request->m_08->m_rot.m);
        Unk_Vec4 start = request->m_08->m_pos;
        auto* block = sub_06aeb40(g_160fe48,&start,&dir,1.5f);
        auto* ctrl = interaction(obj);
        field<bool>(p,0x106c) = ctrl->sub_07ace30();
        bool close = ctrl->IsWithinInteractionRadius(obj,p);
        bool busy = ctrl->vf_e8();
        auto* def = ctrl->sub_07ac430();
        bool pressed = request->m_10 || (field<bool>(def,0x79) && command);
        bool automatic = sub_04e6dc0(obj,search->screen);
        bool group = sub_04e6d50(obj,search->screen);
        bool item = sub_04e6af0(obj);
        if (!(p && sub_07be550(joy(p),0x42f684d3)) && !retained && !(hidePrompt && automatic)) {
            g_15f5110[0xbb] = 1;
            ctrl->vf_60(obj,p,search->candidates[index].flags[0],!close);
        }

        I32 status = availability(ctrl);
        if (status == 0 && pressed && close) {
            nearbyEvent(obj,0xb417598c);
            if (def && field<U32>(def,0x9c) && !suppressed) {
                auto pos = field<BoundFrame>(obj,0xd0).GetLocatorWs().m_pos;
                alignas(Unk_SfxSpawnInfo) U8 info[sizeof(Unk_SfxSpawnInfo)];
                sub_0703250(info,field<U32>(def,0x9c),pos,0);
                sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
            }
        } else if (status == 1) {
            setTarget(p,obj);
            if (automatic && !item && (g_15f5110[0x1a8] || suppressed)) {
                if (sub_04a4ba0(p)) {
                    if (!busy) {
                        ctrl->vf_28(obj,p,false,false);
                        sub_07be5c0(joy(p),0xcace5954);
                    }
                    nearbyEvent(obj);
                } else if (!block && !disabled && pressed && close && !suppressed) {
                    sub_04e6e70(search);
                }
                float buff = g_151dbf8.sub_038d6a0(0xddf99e90,0,0.f,nullptr);
                if (group && buff > 0.f && allowGroup) sub_04e7090(search);
            } else {
                U32 id = sub_04e6ba0(obj);
                bool swap = sub_04e6c70(id) && item;
                bool alternate = swap && (sub_04e6b60(obj) || (!busy && sub_06bf0a0(id)));
                if (close && !block && !disabled && !suppressed &&
                    ((pressed && !swap) || (alternate && request->m_11) || request->m_12)) {
                    if (!busy) {
                        if (!sub_04e6af0(obj) && hasType(obj,0x5a749586)) {
                            if (pressed) ctrl->vf_28(obj,p,request->m_12,false);
                            else if (request->m_12) {
                                sub_07be5c0(joy(p),0xcace5954);
                                sub_04e7280(search,request->m_08,ignoreVisibility,obj);
                            }
                        } else {
                            if (hasType(obj,0x9df97f47)) sub_04a4b80(p);
                            sub_07be5c0(joy(p),0xcace5954);
                            ctrl->vf_28(obj,p,request->m_12,request->m_10);
                        }
                    }
                    nearbyEvent(obj);
                }
                if (request->m_13) {
                    if (!busy) nearbyMessage(p,obj,0x83af3e08);
                    nearbyEvent(obj,0x83af3e08);
                }
            }
        }
    }
    search->scale = request->m_28;
    search->loc = *request->m_08;
    search->special = request->m_14;
    search->flag = field<bool>(request,0x2f);
    search->filterCount = request->m_20;
    search->filter = (const void*)request->m_18;
    return index != -1;
}
