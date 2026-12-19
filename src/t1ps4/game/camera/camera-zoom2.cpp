// t1ps4/src/game/camera/camera-zoom2.cpp (TU 340), 0x29bf20..0x2a6edd, 72 functions.
// PrePlayerAnimUpdate by p4. Other functions by gp4. The path and name occur together in the
// direction and locator assertions at 0x29e4b3, 0x29f54c and 0x29fbeb.
#include "unk/camera-zoom2.h"
#include <math.h>

namespace {
const char kFile[] = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/camera/camera-zoom2.cpp";

// INFERRED: the derived camera and input record layouts are partial.
template<class T> inline T& at(void* base, U32 offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(base) + offset);
}
template<class F> inline F slot(void* obj, U32 offset)
{
    return at<F>(*static_cast<void**>(obj), offset);
}

inline Process* resolve(void* camera, U32 offset)
{
    auto& h = at<Unk_ProcessHandle>(camera, offset);
    return Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

inline bool validPoint(void* camera)
{
    auto& h = at<Unk_ProcessHandle>(camera, 0x568);
    if (!at<U32>(camera, 0x570) || !h.m_pRec || !at<U32>(camera, 0x564))
        return false;
    Process* p = h.m_pRec->m_pProcess;
    return p && p->field_8c == h.m_id;
}

inline bool lowDifficulty()
{
    return at<I32>(g_156a488, 0x2eb8) && !g_15dee08[0x32] &&
           g_15198f8.sub_00727f0() < 2;
}

inline float decay(float x)
{
    return 1.0f / (1.0f + x + x * (x * 0.48f) + x * (x * (x * 0.235f)));
}

inline void damp(float& value, float& velocity, float goal, float rate)
{
    float dt = GetProcessDeltaTime();
    float gain = decay(dt * rate);
    float delta = value - goal;
    float step = dt * (velocity + delta * rate);
    velocity = gain * (velocity - step * rate);
    value = goal + gain * (delta + step);
}

inline void dampDirection(CameraControl* camera, const Unk_Vec4& point, float rate)
{
    auto& dir = at<Unk_Vec4>(camera, 0x590).m;
    auto& velocity = at<Unk_Vec4>(camera, 0x1ef0).m;
    __m128 old = dir;
    sub_029fe60(camera, point);
    float dt = GetProcessDeltaTime();
    __m128 gain = _mm_set1_ps(decay(dt * rate));
    __m128 delta = old - dir;
    __m128 step = _mm_set1_ps(dt) * (velocity + delta * _mm_set1_ps(rate));
    velocity = gain * (velocity - step * _mm_set1_ps(rate));
    __m128 v = dir + gain * (delta + step);
    dir = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), dir);
}

inline bool finite3(__m128 v)
{
    const __m128 mask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return !_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(_mm_permute_ps(v, 0xa4), mask), mask));
}

inline __m128 yzx(__m128 v) { return _mm_permute_ps(v, 9); }

inline __m128 rotate(__m128 q, __m128 v, bool inverse = false)
{
    __m128 a = q * yzx(v), b = v * yzx(q);
    __m128 cross = inverse ? b - a : a - b;
    __m128 c = yzx(cross);
    __m128 d = q * yzx(c), e = yzx(q * cross);
    __m128 offset = UnkV_Splat3(q) * c + yzx(inverse ? e - d : d - e);
    return v + (offset + offset);
}

inline __m128 product(__m128 q, __m128 r)
{
    __m128 neg = _mm_setzero_ps() - q;
    __m128 x = _mm_shuffle_ps(q, neg, 0x1b);
    __m128 y = _mm_permute_ps(_mm_blend_ps(neg, q, 9), 0x4e);
    __m128 z = _mm_permute_ps(_mm_blend_ps(neg, q, 10), 0xb1);
    return ((q * UnkV_Splat3(r) + _mm_setzero_ps()) + x * UnkV_Splat0(r))
           + y * UnkV_Splat1(r) + z * UnkV_Splat2(r);
}

inline __m128 forward(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
    __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 pair = _mm_unpackhi_ps(x * z + w * y, _mm_setzero_ps() - (x * x + y * y));
    __m128 v = _mm_unpackhi_ps(pair, y * z - w * x);
    return v + v + _mm_setr_ps(0,0,1,0);
}

inline Locator filtered(CameraControl* c, const Locator& loc, Character* player)
{
    I32 frame = sub_0a74fc0()->m_frame;
    return sub_02a2370(&at<U8>(c, 0x6e0), loc, &frame, player);
}

inline Locator collisionPose(Character* player)
{
    return at<Unk_NdPlayerCollision>(player, 0x1e30).sub_07fb320(g_15f5110[0x136]);
}

inline bool testPlayer(Character* player)
{
    void* state = at<void*>(player, 0x1088);
    return slot<bool(*)(void*)>(state, 0x2f8)(state);
}

inline Unk_NdMessageManager* messages(CameraControl* c)
{
    return (Unk_NdMessageManager*)(g_15ffd10 + U64(c->m_screenIndex) * 0x1d0);
}
}

// @func 0x0029de40
void PrePlayerAnimUpdate(CameraControl* c, void* params)
{
    if (Process* p = resolve(c, 0x1f90)) {
        at<float>(c, 0x320) = -at<float>(p, 0x204);
        at<float>(c, 0x324) = 0.0f;
    }
    at<bool>(c, 0x5f0) = true;
    Character* player = GetPlayer(c->m_screenIndex);
    auto* item = (ProcessWeaponBase*)resolve(c, 0x1f68);
    auto& itemHandle = at<Unk_ProcessHandle>(c, 0x1f68);
    itemHandle.m_pRec = item ? item->m_pHandle : nullptr;
    itemHandle.m_id = item ? item->field_8c : 0;
    if (g_158a9ae) {
        sub_0c84610(4);
        sub_0c84640("Zoom camera Settings = %s\n", "");
    }
    if (!player || !resolve(c, 0xd0))
        return;

    damp(at<float>(c, 0x1f80), at<float>(c, 0x1f84), at<float>(c, 0x1f88), 8.0f);

    auto& dir = at<Unk_Vec4>(c, 0x590);
    void* settings = at<void*>(player, lowDifficulty() ? 0x2348 : 0x2350);
    bool tracked = false;
    if (c->field_b0->m_frame - at<I32>(c, 0x57c) < I32(at<float>(settings, 8) * 300.0f)) {
        // The rotation is saved before the access hooks on the target.
        auto& handle = at<Unk_ProcessHandle>(c, 0x1fa0);
        Process* p = handle.m_pRec && handle.m_id ? handle.m_pRec->m_pProcess : nullptr;
        if (p && p->field_8c == handle.m_id) {
            __m128 q = at<Unk_Vec4>(c, 0x200).m;
            if (g_177157c | g_177157b) CheckProcessAccessConflict(p);
            if (g_177157d) RecordProcessAccess(p, "", 0, "");
            __builtin_ia32_lfence();
            p->field_46 = 1;
            __builtin_ia32_sfence();
            // INFERRED: only the translation of this sret object is consumed.
            Locator loc = slot<Locator(*)(Process*,U32)>(p, 0x258)(p, 0x3664cf97);
            Unk_Vec4 point = loc.m_pos;
            sub_029fe60(c, point);
            dir.m = rotate(q, dir.m);
            tracked = true;
        }
    }

    auto* input = &at<U8>(params, 0x54);
    auto& blend = at<float>(params, 0x78);
    if (blend < 1.0f && at<bool>(c, 0x1748) &&
        (__builtin_islessgreater(sub_0753620(input, c->m_screenIndex), 0.0f) ||
         __builtin_islessgreater(sub_0753650(input, c->m_screenIndex), 0.0f)) &&
        sub_074c270(sub_0748060(c->m_screenIndex))) {
        using SetAim = void(*)(CameraControl*,const Unk_Vec4&,bool,bool,bool);
        auto set = slot<SetAim>(c, 0x290);
        Unk_Vec4 aim = sub_0510f10(at<void*>(player, 0x1090));
        set(c, aim, false, false, false);
    }
    if (at<float>(g_15f5110, 0x40) > 0) {
        dir.m = rotate(collisionPose(player).m_rot.m, dir.m);
        RECON_ASSERT(finite3(dir.m), "IsFinite(m_cameraDir3D)", kFile, "PrePlayerAnimUpdate", 0x3b0);
    }

    float gain = 1.0f;
    auto& zoom = at<bool>(c, 0x1ed4);
    auto& id = at<U32>(c, 0x530);
    if (item) {
        gain = zoom ? item->sub_06c4f70() : item->sub_06c4d70();
        void* state = at<void*>(player, 0x1098);
        if (slot<bool(*)(void*)>(state, 0x110)(state) && id)
            if (void* data = sub_06bf260(id)) gain *= at<float>(data, 0xa8);
    }

    bool bypass = g_15f5110[0x211] || validPoint(c) || (lowDifficulty() | tracked);
    Unk_Vec4 basis = sub_0c6e230(dir, at<Unk_Vec4>(c, 0x5a0), true);
    Locator seed(_mm_setzero_ps(), basis.m);
    Locator smoothed = filtered(c, seed, player);
    if (bypass) smoothed = seed;
    Unk_Vec4 axis(forward(smoothed.m_rot.m));
    void* controller = &at<U8>(c, 0x1d0);
    using Update = Unk_Vec4(*)(void*,void*,const Unk_Vec4&,bool,const Unk_Vec4&,float,bool);
    auto update = slot<Update>(controller, 8);
    bool full = blend >= 1.0f;
    Unk_Vec4 up = c->vf_240(false);
    Unk_Vec4 adjusted = update(controller, input, axis, full, up, gain, blend < 1.0f);
    if (!tracked) {
        __m128 v = rotate(smoothed.m_rot.m, adjusted.m, true);
        v = rotate(basis.m, v);
        dir.m = v * UnkV_RsqrtNR(UnkV_Dot3(v, v));
    }
    if (g_15f5110[0x211] && sub_029c490(c->m_screenIndex, &smoothed.m_pos, nullptr, nullptr))
        dampDirection(c, smoothed.m_pos, 20.0f);
    RECON_ASSERT(finite3(dir.m), "IsFinite(m_cameraDir3D)", kFile, "PrePlayerAnimUpdate", 0x3e1);

    auto& playerFrame = at<BoundFrame>(player, 0xd0);
    U32 pointId = at<U32>(c, 0x564);
    if (pointId) {
        if (Process* anchor = resolve(c, 0x568)) {
            U8 index = FindAttachPoint((NdGameObject*)anchor, pointId);
            Unk_Vec4 point = GetLocator(sub_07e05f0(anchor), index).m_pos;
            at<Unk_Vec4>(c, 0x5c0).m = point.m - playerFrame.GetLocatorWs().m_pos.m;
            dampDirection(c, point, 60.0f);
        }
    }
    RECON_ASSERT(finite3(dir.m), "IsFinite(m_cameraDir3D)", kFile, "PrePlayerAnimUpdate", 0x3fe);

    auto& active = at<bool>(params, 0x50);
    if (!id || !sub_06bf410(id)) {
        const auto* config = (const Unk_CameraConfig*)g_158a9b0;
        if ((active && !g_15f5110[0x201]) || sub_028c7d0(c->m_screenIndex, &config)) {
            U32 screen = c->m_screenIndex;
            bool flag = at<bool>(c, 0x1ee0);
            bool enabled = zoom;
            float amount = at<float>(params, 0x74);
            sub_029bf40(screen, flag, enabled, (ProcessWeaponBase*)resolve(c, 0x1f68), amount);
        }
    }

    __m128 identity = _mm_setr_ps(0,0,0,1);
    Locator offset(_mm_setzero_ps(), identity);
    bool hasOffset = false;
    if (active) {
        auto* layer = sub_09fad80(sub_07dcc00((NdGameObject*)player));
        if (sub_09fbd30(layer)->sub_09b7080()) {
            Locator ws = playerFrame.GetLocatorWs();
            float scale = ((NdGameObject*)player)->vf_1a0();
            Unk_14bb260 evaluator(player, scale, ws);
            auto* state = const_cast<Unk_AnimStateInstance*>(sub_09fbd30(layer));
            hasOffset = evaluator.Unk_14bb260::vf_18(state, &offset);
        }
    }
    using Position = Unk_Vec4(*)(CameraControl*,const Locator*,bool);
    Unk_Vec4 pos = slot<Position>(c, 0x300)(c, hasOffset ? &offset : nullptr, false);
    __m128 target = pos.m + dir.m;
    if (g_151a350[0xc8]) {
        sub_02a2860(c, nullptr);
        sub_02a2860(c, nullptr);
        sub_0c6e230(dir, c->vf_240(false), true);
    }
    __m128 diff = target - pos.m;
    Unk_Vec4 facing = UnkV_NormalizeOr(diff, UnkV_Dot3(diff, diff), _mm_setr_ps(0,0,1,0));
    Unk_Vec4 rot = sub_0c6e230(facing, c->vf_240(false), true);
    Unk_Vec4 delta = sub_02a2860(c, nullptr);
    sub_02a2bf0(c, pos, delta);
    sub_02a2e20(c);

    Locator original(pos.m, rot.m);
    Locator cameraLoc = original;
    if (!bypass) {
        Locator additive = at<Unk_Camera1f4>(c, 0x540).sub_0750310(
            c->m_screenIndex, original, blend, g_15f5110[0x175]);
        float dt = GetProcessDeltaTime();
        Locator modified = sub_02a39b0(&at<U8>(c, 0x6c4), additive, player, dt);
        cameraLoc = filtered(c, modified, player);
        float angle = 0.5f * sub_0571430(controller);
        __m128 roll = _mm_set1_ps(sinf(angle)) * _mm_setr_ps(0,0,1,0);
        roll = _mm_blend_ps(roll, _mm_set1_ps(cosf(angle)), 8);
        roll *= UnkV_RsqrtNR(UnkV_Dot4(roll, roll));
        cameraLoc.m_rot.m = product(cameraLoc.m_rot.m, roll);
    }
    Unk_Vec4 correction(identity);
    if (at<float>(g_15f5110, 0x40) > 0)
        correction = collisionPose(GetPlayer(c->m_screenIndex)).m_rot;
    Locator next = filtered(c, original, player);
    if (bypass) next = original;
    using Finish = void(*)(void*,const Locator&,void*,const Unk_Vec4&);
    slot<Finish>(controller, 0x10)(controller, next, input, correction);
    RECON_ASSERT(sub_0c6e5d0(cameraLoc.m_rot), "IsNormal(cameraLoc.Rot())",
                 kFile, "PrePlayerAnimUpdate", 0x447);
    RECON_ASSERT(finite3(cameraLoc.m_pos.m), "IsFinite(cameraLoc.GetTranslation())",
                 kFile, "PrePlayerAnimUpdate", 0x448);

    LookupPointer(0x803f0e5d);
    LookupPointer(0x86c52473);
    if (at<U8>(g_156a480, 0xf31) & 2) at<I32>(c, 0x55c) = sub_0a74fc0()->m_frame;
    void* data = id ? sub_06bf260(id) : nullptr;
    if (item && item->sub_06c0c30()) {
        auto& pending = at<bool>(c, 0x1ed5);
        if (g_15f5110[3]) {
            zoom = true;
        } else {
            if (pending && !testPlayer(player) && item->sub_06c65a0()) {
                zoom = true;
                pending = false;
            }
            if (sub_07be4e0(&at<Unk_PlayerJoypad>(player, 0x1cb0), 0x34b7be91, false)) {
                pending = false;
                if (zoom || !testPlayer(player)) {
                    zoom = !zoom;
                    if (zoom) {
                        U32 key = data && at<U32>(data, 0x188) == 0x84713f65 ? 0x659e07e7 : 0x1f55dec7;
                        sub_04f4bd0(g_15eed78, 1, key, 0);
                        if (item->sub_06c4e70() > 0)
                            sub_04f4bd0(g_15eed78, 1, 0x50b36350, 0);
                    }
                }
            }
        }
    }

    auto& value = at<float>(c, 0x1ed8);
    auto& velocity = at<float>(c, 0x1edc);
    float overrideValue = at<float>(g_15f5110, 0xbc);
    if (overrideValue > 0) {
        value = overrideValue;
        velocity = 0;
    } else {
        float goal = at<float>(c, 0x6b4);
        if (!(goal > 0)) {
            auto& last = at<float>(c, 0x1f78);
            auto& cached = at<bool>(c, 0x1f7c);
            if (item && zoom && item->sub_06c4e70() > 0) {
                goal = item->sub_06c4e70();
            } else if (item) {
                goal = item->sub_06c4c70();
                bool flag = item->sub_06c1b40();
                if ((g_15f5110[3] || flag) && testPlayer(player)) goal = 45.0f;
                if (goal > 0) {
                    last = goal;
                    cached = true;
                } else goal = last;
            } else goal = cached ? last : 45.0f;
        }
        if (at<float>(c, 0x538) > 0) goal = at<float>(c, 0x538);
        if (!zoom && id) {
            Process* object = (Process*)player;
            Unk_ProcessHandle handle = {object->m_pHandle, object->field_8c};
            float adjustedGoal = g_151dbf8.sub_038d730(0xe21c421c, id, handle, goal, nullptr);
            if (__builtin_fabsf(adjustedGoal - goal) > 0.1f) {
                auto* scale = (float*)LookupPointerOrDefault(0x75533ecb, nullptr);
                float elapsed = float(c->field_b0->m_frame - at<I32>(c, 0x580)) / 300.0f;
                float t = elapsed / (scale ? *scale : 3.0f);
                t = !(t <= 1.0f) ? 1.0f : t >= 0.0f ? t : 0.0f;
                float weight = t * (t * (3.0f - 2.0f * t));
                goal = (1.0f - weight) * goal + weight * adjustedGoal;
            }
        }
        damp(value, velocity, goal, 20.0f);
    }

    Locator ws = playerFrame.GetLocatorWs();
    auto& local = at<Locator>(c, 0x5d0);
    local.m_pos.m = rotate(ws.m_rot.m, cameraLoc.m_pos.m - ws.m_pos.m, true);
    __m128 conjugate = _mm_xor_ps(ws.m_rot.m, _mm_setr_ps(-0.0f,-0.0f,-0.0f,0));
    local.m_rot.m = product(conjugate, cameraLoc.m_rot.m);
    Unk_Vec4 check = local.m_rot;
    RECON_ASSERT(sub_0c6e5d0(check), "IsNormal(m_cameraLocAlignSpace.Rot())",
                 kFile, "PrePlayerAnimUpdate", 0x4dd);
    RECON_ASSERT(finite3(local.m_pos.m), "IsFinite(m_cameraLocAlignSpace.GetTranslation())",
                 kFile, "PrePlayerAnimUpdate", 0x4de);
    if (sub_0753620(input, c->m_screenIndex) > 0 ||
        sub_0753650(input, c->m_screenIndex) > 0 ||
        at<float>(input, 0) > 0 || at<float>(params, 0x58) > 0)
        at<bool>(c, 0x560) = false;

    const U32 message = 0x80f76271;
    auto& timer = at<float>(c, 0x1f8c);
    bool eligible = false;
    if (item && active && item->sub_06c0c30()) {
        bool flag = item->sub_06c1b40();
        eligible = !g_15f5110[3] && !flag;
    }
    if (!eligible || zoom) {
        sub_0841d70(messages(c), message);
        if (eligible) g_151a430 = 0;
        timer = 0;
    } else if (!sub_0844640(messages(c), message)) {
        timer += GetProcessDeltaTime();
        if (timer > 1.0f) {
            if (g_151a430 > 4.0f) {
                Unk_NdMessage msg = {};
                sub_0844430(messages(c), message, &msg);
                sub_08444c0(messages(c), message, 1, msg.m_flags);
            }
            sub_0841560(messages(c), message);
            g_151a430 += GetProcessDeltaTime();
        }
    }
}

// Additional camera-zoom2.cpp routines (gp4), 0x29bf20..0x2a6edd.
// INFERRED: helpers for offsets in the derived camera and its aim controller.
namespace {
using V=Unk_Vec4;
inline U8* ptr(void* p,int n) { return (U8*)p+n; }
inline float& fl(void* p,int n) { return at<float>(p,n); }
inline U32& word(void* p,int n) { return at<U32>(p,n); }
inline U8& flag(void* p,int n) { return at<U8>(p,n); }
inline V& vec(void* p,int n) { return at<V>(p,n); }
inline float len(__m128 v) { return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0]; }
inline float sat(float x) { return x<=1 ? (x>=0 ? x : 0) : 1; }
inline float smooth(float x) { return x*(x*(3-2*x)); }
inline __m128 blend(__m128 a,__m128 b,float t) { return a+(b-a)*_mm_set1_ps(t); }
inline __m128 unit(__m128 v,__m128 fallback=_mm_setzero_ps()) {
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback);
}
// A zero accumulator the scaled offset is added to (0x2a54e0: zero stored first, then
// vaddps term, acc), so a -0 term comes back as +0.
inline V correction(void* p) {
    __m128 acc=_mm_setzero_ps();
    if (flag(p,0x624)) {
        float x=fl(p,0x628)-fl(p,0x610), y=fl(p,0x62c)-fl(p,0x614), z=fl(p,0x630)-fl(p,0x618);
        acc=_mm_setr_ps(x,z,-y,z)*_mm_set1_ps(fl(p,0x1f80))+acc;
    }
    return acc;
}
inline Locator playerFrame(void* p,const Locator* input) {
    auto player=GetPlayer(word(p,0xf0));
    if (word(p,0x53c)==11) return sub_05421e0((NdGameObject*)player).GetLocatorWs();
    auto loc=input ? *input : at<BoundFrame>(player,0xd0).GetLocatorWs();
    loc.m_pos.m+=vec(p,0x5b0).m;
    return loc;
}
}

// @func 0x0029bf20
void sub_029bf20() { g_15e1f70[0].sub_04b8d20(0,1,1,1); }

// @func 0x0029c350
void sub_029c350(U32 i,void* state,bool full,float amount,float scale,float t) {
    float fade=0;
    if (state && fl(state,0xf0)!=0) {
        t=t<1 ? t : 1;
        fade=1-2*t;
        if (fade<0) fade=0;
    }
    float s=full ? 1 : sat(2*(amount-.5f));
    g_15e1f70[i].sub_04b8d20(i,smooth(s)*scale,t,fade);
}

// @func 0x0029c400
float sub_029c400(float x) { return sub_1085fb0(x*3.5f,1,0)*sub_1085fb0(x,1,0); }

// @func 0x0029c450
float sub_029c450(float x) { return sub_1085fb0(x*3.5f,1,0)*sub_1085fb0(x,0,0); }

// @func 0x0029ddf0
bool sub_029ddf0(void* p) { return g_15f5110[0x211] || validPoint(p); }

// @func 0x002a3db0
float sub_02a3db0(void* p) {
    float value=fl(p,0x544);
    if (!flag(p,0x549)) return value;
    float w=fl(p,0x550);
    return (1-w)*fl(p,0x54c)+w*value;
}

// @func 0x002a40d0
V sub_02a40d0(void* p,Unk_Camera339::Probes* probes,const V& eye,const V& origin,const V& via) {
    auto id=word(p,0x530);
    auto info=id ? sub_06bf260(id) : nullptr;
    if (g_15f5110[0xdd] || (info && flag(info,0x1a8))) return origin;
    V a=eye,b=via;
    auto r=sub_029bcb0(probes,a,origin,b);
    fl(p,0x1ed0)=r.fraction;
    return r.pos;
}

// @func 0x002a4190
V* sub_02a4190(void* p) {
    if (flag(p,0x560)) return &vec(p,0x1750);
    auto player=GetPlayer(word(p,0xf0));
    vec(p,0x1760)=sub_0510f10(at<void*>(player,0x1090));
    return &vec(p,0x1760);
}

// @func 0x002a50a0
V sub_02a50a0(void* p,const Locator* loc) { return playerFrame(p,loc).m_pos; }

// @func 0x002a5180
void sub_02a5180(CameraControl* c) {
    c->CameraControl::vf_1c0();
    sub_0841d70(messages(c),0x80f76271);
}

// @func 0x002a51c0
Locator sub_02a51c0(void* p,const Locator* loc) { return playerFrame(p,loc); }

// @func 0x002a5400
V sub_02a5400(void* p) {
    float z=fl(p,0x600);
    auto d=_mm_setr_ps(-fl(p,0x5f8),z,-fl(p,0x5fc),z)-correction(p).m;
    if (flag(p,0x6c0)) d[0]=0.f-d[0];   // vsubps from zero (0x2a54c5), not a sign flip
    return d;
}

// @func 0x002a54e0
V sub_02a54e0(void* p) {
    return correction(p);
}

// @func 0x002a5c70
void* sub_02a5c70(void*,void*) { return nullptr; }

// @func 0x002a5c80
void* sub_02a5c80(void*,void* mem) {
    if (!mem) mem=::operator new(0x1fc0);
    sub_029ce40(mem);
    return mem;
}

// @func 0x002a66f0
void sub_02a66f0(void* p) { word(p,0x580)=word(at<void*>(p,0xb0),16); }

// @func 0x002a6710
void sub_02a6710(CameraControl* p) {
    at<void**>(p,0)=vt_0149c8e0+2;
    sub_0927c10((Unk_CastJob*)ptr(p,0x17c0));
    p->CameraControl::~CameraControl();
}

// @func 0x002a6750
void sub_02a6750(CameraControl* p) { sub_02a6710(p); ::operator delete(p); }

// @func 0x002a6790
void sub_02a6790(CameraControl* p,I64 delta,uintptr_t lo,uintptr_t hi) {
    auto aim=ptr(p,0x1d0);
    slot<void(*)(void*,I64,uintptr_t,uintptr_t)>(aim,32)(aim,delta,lo,hi);
    p->CameraControl::vf_10(delta,lo,hi);
}

// @func 0x002a67e0
bool sub_02a67e0(void* p) { return at<bool>(p,0x1ed4); }

// @func 0x002a67f0
float sub_02a67f0(void* p) { return fl(p,0x544); }

// @func 0x002a6800
V sub_02a6800(CameraControl* p,bool useVector) {
    return flag(p,0x561) ? vec(p,0x5a0) : p->CameraControl::vf_240(useVector);
}

// @func 0x002a6840
void sub_02a6840(void*) {}

// @func 0x002a6850
void sub_02a6850(void*) {}

// @func 0x002a6860
void sub_02a6860(void* p,const V& v) { vec(p,0x5b0)=v; }

// @func 0x002a6870
void sub_02a6870(void*) {}

// @func 0x002a6880
void sub_02a6880(void*) {}

// @func 0x002a6890
void sub_02a6890(void* p,bool save) {
    if (save) flag(p,0x1ed5)=flag(p,0x1ed4);
    flag(p,0x1ed4)=0;
}

// @func 0x002a68b0
void sub_02a68b0(void* p,const V& v) { vec(p,0x5a0)=v; flag(p,0x561)=1; }

// @func 0x002a68d0
float sub_02a68d0(void* p) { return fl(p,0x1ed0); }

// @func 0x002a68e0
const void* sub_02a68e0(void* p) { return LookupPointer(word(p,0x5f4)); }

// @func 0x002a68f0
U32 sub_02a68f0(void* p) { return word(p,0x534); }

// @func 0x002a6900
bool sub_02a6900(void*) { return false; }

// @func 0x002a6910
bool sub_02a6910(void*) { return true; }

// @func 0x002a6920
void sub_02a6920(void*) {}

// @func 0x002a6930
U32 sub_02a6930(void* p) { return word(p,0x530); }

// @func 0x002a6940
Locator sub_02a6940(void* p,const Locator& loc) {
    Locator result;
    result.m_pos=rotate(loc.m_rot.m,vec(p,0x5d0).m)+loc.m_pos.m;
    result.m_rot=product(loc.m_rot.m,vec(p,0x5e0).m);
    return result;
}
struct Unk_ZoomPair { float x,y; };

// @func 0x002a6a20
Unk_ZoomPair sub_02a6a20(void* p) {
    float x=fl(p,0x620);
    return {flag(p,0x6c0) ? -x : x,fl(p,0x61c)};
}

// @func 0x002a6a50
U32 sub_02a6a50(void* p) { return word(p,0x53c); }

// @func 0x002a6a60
U64 sub_02a6a60(void* p) {
    auto aim=ptr(p,0x1d0);
    return slot<U64(*)(void*)>(aim,40)(aim);
}

// @func 0x002a6a80
Process* sub_02a6a80(void* p) {
    auto& h=at<Unk_ProcessHandle>(p,0x520);
    return Unk_ProcessFromHandleNoMark(h);
}

// @func 0x002a6b00
void sub_02a6b00(void* p,const V& rot) { vec(p,0x590)=rotate(rot.m,vec(p,0x590).m); }

// @func 0x002a6b70
void sub_02a6b70(void* p,void* event) { sub_056dd80(ptr(p,0x1d0),event); }

// INFERRED: a one-word class with its own assignment; the copies in 0x2a6b80 are not merged into one
// store through a selected address, as they are for plain words [V 0x2a6ba3, 0x2a6bac].
struct Word2a6b80 {
    U32 value;
    Word2a6b80& operator=(const Word2a6b80& other) { value=other.value; return *this; }
};

// @func 0x002a6b80
void sub_02a6b80(void* p,Word2a6b80* a,Word2a6b80* b) {
    *a=at<Word2a6b80>(p,0x678);
    if (fl(p,0x1f88)>0 && flag(p,0x624)) {
        *b=at<Word2a6b80>(p,0x634);
        return;
    }
    *b=at<Word2a6b80>(p,0x67c);
}

// @func 0x002a6bc0
void sub_02a6bc0(void* p,bool enabled) {
    fl(p,0x1f88)=enabled ? 1.0f : 0.0f;
    if (!flag(p,0x5f0)) { fl(p,0x1f80)=fl(p,0x1f88); fl(p,0x1f84)=0; }
}

#include <string.h>
#include <float.h>

namespace {
template<class R,class... T> inline R call(void* p,int offset,T... args) {
    return slot<R(*)(void*,T...)>(p,offset)(p,args...);
}
inline bool test(void* p,int n,int v) { return call<bool>(at<void*>(p,n),v); }
inline float reticleScale(Process* player,ProcessWeaponBase* weapon,bool enabled) {
    if ((!weapon || !weapon->sub_06c0c30()) && enabled) return 1;
    if (test(player,0x1090,0xa0) || !test(player,0x10a8,0x98) ||
        (weapon && !call<U32>(weapon,0x6b8))) return .25f;
    Unk_BoxedValue answer,blank={};
    sub_0a71ca0(&answer,nullptr,0,0xb324d8a,player->m_pHandle,player->field_8c,
                 &blank,&blank,&blank,&blank);
    return answer.m_type && (U8)answer.m_value ? .25f : 1;
}
}

// @func 0x0029bf40
void sub_029bf40(I32 screen,bool full,bool enabled,ProcessWeaponBase* weapon,float amount) {
    auto player=(Process*)GetPlayer(screen);
    if (!player) return;
    bool special=weapon && weapon->sub_06c14d0();
    float scale=reticleScale(player,weapon,enabled);
    bool state=test(player,0x1088,0x208);
    U32 id=sub_0a7f240(player);
    bool show=false;
    if (state) {
        switch (id) {
        case 0xb67442a2: show=g_15f5110[0x153] || g_15dee08[0x32]; break;
        case 0x06074763: show=test(player,0x1160,0x60); break;
        case 0xe38bfe06: case 0x50b12ba3: case 0x8170e17c: case 0xa62fcfd5:
        case 0x1d5fb978: case 0x2fd87916: case 0x5ad4ad3f: show=true; break;
        case 0x48c615d8: case 0xa4e760f7: case 0x12d842c0: case 0xf34dd4be:
        case 0x6954787b: show=!special; break;
        }
    } else show=special && (id==0xf60bc7de || id==0x7de422f3 || id==0x48c615d8);
    if (call<void*>(player,0x728) && sub_06c0f30(call<void*>(player,0x728))==0xbae7bafd) show=false;
    if (!test(player,0x10a8,0x98) || !show || g_158a9af) return;
    auto info=weapon ? sub_06c1070(weapon) : nullptr;
    float t=call<float>(at<void*>(player,0x1098),0xd8);
    // Inlined version of 0x29c350 uses the zero settings field as its upper bound.
    float limit=1,fade=0;
    if (info) {
        limit=fl(info,0xf0);
        if (limit!=0) {
            limit=1;
            t=t<1 ? t : 1;
            fade=1-t*2;
            if (fade<0) fade=0;
        }
    }
    float w=full ? limit : sat((amount-.5f)*2);
    if (w>limit) w=limit;
    g_15e1f70[screen].sub_04b8d20(screen,smooth(w)*scale,t,fade);
}

// @func 0x0029c490
bool sub_029c490(I32 screen,V* result,void* filter,void* ownerOut) {
    *result=_mm_setzero_ps();
    auto loc=sub_074a020(screen);
    Unk_Targetable* candidates[255];
    U32 count=g_15e1f70[screen].sub_04b7a70(candidates,255,false,false);
    float threshold=0,limit=FLT_MAX;
    if (filter) {
        limit=fl(filter,4);
        threshold=sub_1085fb0(fl(filter,0)*.01745329252f,1,0);
        if (threshold<0) threshold=0;
    }
    auto faction=sub_0062b50(screen);
    auto dir=forward(loc.m_rot.m);
    float best=FLT_MAX;
    V pos=_mm_setzero_ps();
    Process* selected=nullptr;
    for (U32 i=0;i<count;++i) {
        auto target=candidates[i];
        auto owner=target->sub_07b0b00();
        if (owner && !g_1645f10.sub_07ce550(flag(owner,0x178),faction)) continue;
        // The second owner lookup is unconditional in the original.
        V point=call<V>(target->sub_07b0b00(),0x258,0x3664cf97u);
        auto d=point.m-loc.m_pos.m;
        if (UnkV_Dot3(dir,unit(d))[0]<threshold) continue;
        float offset=len(d-dir*UnkV_Dot3(d,dir));
        if (offset<best && len(d)<limit) {
            selected=target->sub_07b0b00();
            pos=point;
            best=offset;
        }
    }
    if (!(best<FLT_MAX)) return false;
    if (ownerOut) *(Process**)ownerOut=selected;
    *result=pos;
    return true;
}

// @func 0x0029ce40
void sub_029ce40(void* p) {
    sub_07426b0(p);
    at<void**>(p,0)=vt_0149c8e0+2;
    sub_056b390(ptr(p,0x1d0));
    word(p,0x534)=0;
    fl(p,0x538)=-1;
    word(p,0x53c)=word(p,0x544)=0;
    flag(p,0x548)=1;
    flag(p,0x549)=0;
    memset(ptr(p,0x568),0,12);
    memset(ptr(p,0x578),0,12);
    memset(ptr(p,0x54c),0,22);
    vec(p,0x590)=_mm_setr_ps(0,0,1,0);
    vec(p,0x5a0)=_mm_setr_ps(0,1,0,0);
    memset(ptr(p,0x5b0),0,48);
    vec(p,0x5e0)=_mm_setr_ps(0,0,0,1);
    flag(p,0x5f0)=word(p,0x5f4)=flag(p,0x6c0)=0;
    word(p,0x6d8)=0;
    memset(ptr(p,0x6c4),0,16);
    fl(p,0x6d4)=1;
    fl(p,0x6c4)=6.25f;
    word(p,0x6d8)=(I32)(sub_0c6f700()*300);
    memset(ptr(p,0x6e0),0,12);
    flag(p,0x6f0)=0;
    vec(p,0x1730)=_mm_setzero_ps();
    word(p,0x1744)=flag(p,0x1748)=0;
    memset(ptr(p,0x1750),0,32);
    sub_0936f00((Unk_CastJob*)ptr(p,0x17c0));
    for (int i=0;i<10;++i) {
        auto hit=ptr(p,0x18c0+i*0xa0);
        vec(hit,0)=_mm_setzero_ps();
        at<U64>(hit,0x20)=0;
        fl(hit,0x28)=-1;
        word(hit,0x50)=0;
        memset(hit+0x30,0,28);
    }
    fl(p,0x1ed0)=1;
    flag(p,0x1ed4)=flag(p,0x1ed5)=0;
    word(p,0x1edc)=flag(p,0x1ee0)=0;
    vec(p,0x1ef0)=_mm_setzero_ps();
    new (ptr(p,0x1f00)) BoundFrame;
    flag(p,0x1f60)=0;
    memset(ptr(p,0x1f68),0,12);
    word(p,0x1f78)=flag(p,0x1f7c)=0;
    memset(ptr(p,0x1f90),0,12);
    memset(ptr(p,0x1fa0),0,12);
    word(p,0x1edc)=0;
    memset(ptr(p,0x1f80),0,12);
}

// @func 0x002a6c00
void sub_02a6c00() {
    g_158a970=0;
    const char* base="ICameraControlZoom";
    const char* name="CameraControlZoom2";
    U32 id=StringToStringId(base,true);
    sub_0beb8e0(&g_158a9d8,(void*)base,id,sub_02a5c70,0x10000,StringToStringId("CameraControl",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_158a9d8,g_1520448);
    id=StringToStringId(name,true);
    sub_0beb8e0(&g_158aa68,(void*)name,id,sub_02a5c80,0x10000,StringToStringId(base,true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_158aa68,g_1520448);
    auto p=g_158ab00;
    memset(p,0,12);
    fl(p,12)=g_115de80;
    fl(p,16)=fl(p,20)=-1;
    flag(p,24)=flag(p,25)=0;
    memset(p+0x40,0,12);
    flag(p,0x50)=0;
    memset(p+0x54,0,16);
    word(p,0x60)=0x3d889512;
    flag(p,0x64)=g_158a9a4[0]!=0;
    if (auto player=GetPlayer(0)) {
        word(p,0x60)=sub_028d5d0(word(p,0x60),(Process*)player);
        auto movement=ptr(player,0x2528);
        flag(p,0x65)=sub_0472b10(movement)[0x88];
        auto controller=at<void*>(player,0x2640);
        flag(p,0x66)=controller && call<bool>(controller,0x40,at<void*>(player,0x2530));
        float speed=len(vec(player,0x230).m);
        auto info=sub_0472930(movement,sub_0472860(movement));
        fl(p,0x68)=sat(speed/(*(const float*)(info+0x10)));
    }
    new (g_158a9b0) Unk_CameraConfig("kCameraZoom",name,(Unk_CameraStartInfo*)p,0x70,
                                    Unk_CameraKind(4,0),Unk_CameraPriority(2));
    __cxa_atexit(sub_0a26d50,g_158a9b0,g_1520448);
}

namespace {
inline __m128 relativeOffset(void* p,int n,bool add) {
    auto z=fl(p,n+8);
    auto d=_mm_setr_ps(-fl(p,n),z,-fl(p,n+4),z);
    auto change=correction(p).m;
    d=add ? d+change : d-change;
    if (flag(p,0x6c0)) d[0]=-d[0];
    return d;
}
inline __m128 look(void* p,const V* direction=nullptr) {
    auto up=((CameraControl*)p)->vf_240(false);
    return sub_0c6e230(direction ? *direction : vec(p,0x590),up,true).m;
}
inline float wrap(float x) {
    x=fmodf(x,360);
    return x<-180 ? x+360 : x>180 ? x-360 : x;
}
inline V horizontal(float degrees) {
    float a=wrap(degrees)*.01745329252f;
    float x=sub_1085fb0(a,0,0),z=sub_1085fb0(a,1,0);
    return _mm_setr_ps(x,0,z,0);
}
}

// @func 0x002a2860
V sub_02a2860(void* p,const V* input) {
    auto offset=relativeOffset(p,0x610,true);
    auto loc=playerFrame(p,(const Locator*)input);
    return loc.m_pos.m+rotate(loc.m_rot.m,offset);
}

// @func 0x002a2a60
V sub_02a2a60(void* p,const Locator* loc) {
    auto base=sub_02a2860(p,(const V*)loc);
    auto q=look(p);
    return base.m+rotate(q,relativeOffset(p,0x604,false));
}

// @func 0x002a2bf0
void sub_02a2bf0(void* p,const V& eye,const V& via) {
    vec(p,0x17a0)=sub_02a2a60(p,nullptr);
    vec(p,0x1790)=eye;
    vec(p,0x1780)=via;
    if (!g_15f5110[0xdd]) {
        float a=fl(p,0x6b8),b=fl(p,0x6bc),t=.24f;
        if (a>0 && a<t) t=a;
        if (b>0 && b<t) t=b;
        sub_029ba90((Unk_Camera339::Probes*)ptr(p,0x1770),vec(p,0x1790),vec(p,0x17a0),
                    vec(p,0x1780),vec(p,0x590),t,.24f);
    }
}

// @func 0x002a5280
V sub_02a5280(void* p,const V* dir) {
    auto q=look(p,dir);
    return rotate(q,sub_02a5400(p).m);
}

// @func 0x002a5560
bool sub_02a5560(CameraControl* c,void* info) {
    if (!c->CameraControl::vf_190(*(Unk_CameraStartInfo*)info)) return false;
    if (word(c,0x5f4)!=word(info,0x60) || flag(info,0x64)!=flag(c,0x6c0)) return false;
    auto id=word(g_15f5110,0x228);
    if (id && id!=word(c,0x564)) return false;
    auto& h=at<Unk_ProcessHandle>(g_15f5110,0x218);
    if (h.m_pRec && h.m_id) {
        auto a=resolve(g_15f5110,0x218);
        if (a!=resolve(g_15f5110,0x218)) return false;
    }
    return word(info,0x5c)==word(c,0x530);
}

// @func 0x002a56f0
void sub_02a56f0(void* p,V* point) {
    auto& dir=vec(p,0x590);
    V old=dir;
    if (g_15f5110[0x211]) {
        vec(p,0x1ef0)=_mm_setzero_ps();
        V target;
        if (sub_029c490(word(p,0xf0),&target,nullptr,nullptr)) *point=target;
    }
    sub_029fe60(p,*point);
    // Q14: Dot3P reproduces the original's add operand order.
    if (!g_15f5110[0x211] && UnkV_Dot3P(old.m,dir.m)[0]<sub_1085fb0(.26179939f,1,0)) dir=old;
    RECON_ASSERT(finite3(dir.m),"IsFinite(m_cameraDir3D)",kFile,"SetCameraToMaintainPoint",0x784);
}

// @func 0x002a5820
float sub_02a5820(void* context,float degrees) {
    V dir=horizontal(degrees);
    Locator loc=call<Locator>(at<void*>(context,8),0,&dir);
    V origin=call<V>(at<void*>(context,0),0x300,&loc,&dir);
    auto z=_mm_setr_ps(0,0,1,0);
    auto d=unit(_mm_blend_ps(vec(context,16).m-origin.m,_mm_setzero_ps(),10),z);
    auto right=unit(_mm_setr_ps(dir.m[2],0,-dir.m[0],0),z);
    return UnkV_Dot3(d,right)[0];
}

// @func 0x002a5a10
V sub_02a5a10(void* p,const Locator* loc,const V* dir) {
    playerFrame(p,loc);
    auto offset=sub_02a5280(p,dir);
    return offset.m+sub_02a2860(p,(const V*)loc).m;
}

struct Unk_ZoomSettings { U32 id; bool flip; };

// @func 0x002a62a0
Unk_ZoomSettings sub_02a62a0(U32 mode,U32 item,int screen,int side) {
    U32 kind=item ? sub_06bf3a0(item) : 0;
    bool a=kind==0 || kind==5 || kind==10;
    bool b=kind==2 || kind==3 || kind==11;
    bool alt=side!=0;
    switch (mode) {
    case 1: case 2:
        return {a?0x6f32eeb2u:b?0x5e86c6d8u:kind==13?0x97491f1bu:0x2250c0ecu,mode==2};
    case 3: case 4: return {a?0x88e166c7u:b?0x5cfef4d1u:0x82f8eff2u,false};
    case 6: return {0x8bc71f88,false};
    case 7: RECON_ASSERT(false,"false",kFile,"GetZoomCameraSettingsId",0x946); break;
    case 8: return {0x71e276f5,false};
    case 9: return {0x6de4014,false};
    case 10: return {0xa84bef54,false};
    case 11: {
        auto p=(Process*)GetPlayer(screen);
        Unk_BoxedValue out,blank={};
        sub_0a71ca0(&out,nullptr,0,0x3e81b0b9,p?p->m_pHandle:nullptr,p?p->field_8c:0,
                     &blank,&blank,&blank,&blank);
        if ((U32)out.m_value) return {(U32)out.m_value,false};
        break;
    }
    case 12: return {0xa8059b4a,false};
    case 13: break;
    case 14: return {0x4730c541,false};
    case 16: return {a?0x6f32eeb2u:0x72d922c6u,false};
    case 17: return {a?0x5c0232au:0xed0f07cdu,false};
    case 18: case 19: return {a?0x88e166c7u:b?0xd7f7c022u:0xbec9a04au,mode==18};
    case 20: return {0xd5f9c25e,false};
    case 21: return {0xdaaa9f22,false};
    case 22: return {0xfea2beac,false};
    case 24: return {a?0x813bb4c1u:b?0x2fb80936u:kind==13?0x41174f54u:0xf9ad460eu,alt};
    case 25: case 26:
        return {a?0xe3e98d42u:b?0xc1a98074u:kind==13?0x5e95b78u:0x3690fa07u,mode==26};
    case 27: if (b) return {0xc0625b47,alt};
        // fall through
    case 23:
        if (item==0xd5078efe) return {0x9a2755f6,alt};
        if (a) return {item==0x5f11144c ? 0xd4327941u : 0x54550062u,alt};
        return {b?0x310ac969u:kind==13?0x38c79608u:0x45eed1a4u,alt};
    default:
        if (item==0xd5078efe) return {0xfe324ec7,alt};
        if (a) return {0x3d889512,alt};
        if (b) return {item==0x5f11144c ? 0xcf9f53a6u : 0x384d79fdu,alt};
        return {kind==13?0x1b0abd0bu:0x14a3c709u,alt};
    }
    RECON_ASSERT(false,"result.settingsId != INVALID_STRING_ID",kFile,"GetZoomCameraSettingsId",0xa49);
    return {0,false};
}

// @func 0x002a5ec0
void sub_02a5ec0(void* p) {
    auto s=sub_02a62a0(word(p,0x54),word(p,0x5c),0,g_158a9a4[0]);
    word(p,0x60)=s.id;
    flag(p,0x64)=s.flip;
    if (auto player=GetPlayer(0)) {
        word(p,0x60)=sub_028d5d0(word(p,0x60),(Process*)player);
        auto movement=ptr(player,0x2528);
        flag(p,0x65)=sub_0472b10(movement)[0x88];
        auto controller=at<void*>(player,0x2640);
        flag(p,0x66)=controller && call<bool>(controller,0x40,at<void*>(player,0x2530));
        float speed=len(vec(player,0x230).m);
        auto info=sub_0472930(movement,sub_0472860(movement));
        fl(p,0x68)=sat(speed/(*(const float*)(info+0x10)));
    }
}
namespace {
inline void resetStart(void* p,U32 mode) {
    memset(p,0,12);
    fl(p,12)=g_115de80;
    fl(p,16)=fl(p,20)=-1;
    flag(p,24)=flag(p,25)=0;
    memset(ptr(p,0x40),0,12);
    flag(p,0x50)=0;
    word(p,0x54)=mode;
    word(p,0x58)=word(p,0x5c)=0;
}
}

// @func 0x002a5cb0
void sub_02a5cb0(void* p,U32 mode,BoundFrame* frame,void* weapon) {
    resetStart(p,mode);
    at<Locator>(p,0x20)=frame->GetLocatorWs();
    flag(p,0x50)=1;
    if (auto body=at<RigidBodyHandle>(frame,8).ToBody())
        if (auto owner=sub_0a6c2d0(body)) word(p,0x58)=word(owner,0xa8);
    if (weapon) word(p,0x5c)=sub_06c0f30(weapon);
    sub_02a5ec0(p);
}

// @func 0x002a6020
void sub_02a6020(void* p,void* weapon) {
    resetStart(p,0);
    flag(p,0x64)=0;
    if (weapon) word(p,0x5c)=sub_06c0f30(weapon);
    sub_02a5ec0(p);
}

// INFERRED: the GetLocator() of the assert text in 0x2a61f0: the locator when the flag is set, else NULL.
static inline const Locator* CoverLocator(void* p) { return flag(p,0x50) ? &at<Locator>(p,0x20) : nullptr; }

// @func 0x002a61f0
bool sub_02a61f0(void* p,BoundFrame* frame) {
    if (!word(p,0x54)) return false;
    RECON_ASSERT(CoverLocator(p),"GetLocator()",kFile,"GetCoverLocation",0x85b);
    frame->SetLocatorWs(*CoverLocator(p));
    if (auto id=word(p,0x58))
        if (auto obj=sub_07eaa10(id)) frame->sub_0a7c150(sub_07e5540((NdGameObject*)obj,0));
    return true;
}

namespace {
inline __m128 conjugate(__m128 v) { return _mm_xor_ps(v,_mm_setr_ps(-0.f,-0.f,-0.f,0)); }
inline __m128 axisAngle(__m128 axis,float degrees) {
    float a=degrees*.01745329252f*.5f;
    float s=sub_1085fb0(a,0,0),c=sub_1085fb0(a,1,0);
    auto q=_mm_blend_ps(axis*_mm_set1_ps(s),_mm_set1_ps(c),8);
    return q*UnkV_RsqrtNR(UnkV_Dot4(q,q));
}
inline __m128 rotation(float x,float y) {
    auto pitch=axisAngle(_mm_setr_ps(1,0,0,0),x);
    auto yaw=axisAngle(_mm_setr_ps(0,1,0,0),y);
    return product(pitch,yaw);
}
inline float strength(Character* player) {
    auto p=(Process*)player;
    Unk_ProcessHandle handle={p?p->m_pHandle:nullptr,p?p->field_8c:0};
    return g_151dbf8.sub_038d490(0x6ed94885,handle,1,nullptr);
}
inline Unk_ZoomPair sample(void* params,float t,float scale) {
    float phase=t*fl(params,12);
    float y=fl(params,16)*sub_1085fb0(phase,1,0);
    float x=fl(params,4)*sub_1085fb0(phase*2,0,0);
    return {x*scale,y*scale};
}
inline __m128 cross(__m128 a,__m128 b) { return yzx(a*yzx(b)-b*yzx(a)); }
}

// @func 0x0029c8f0
void sub_029c8f0(Locator* loc,void* p,const V& offset,U32 id,Unk_ProcessHandle h) {
    if (!id) return;
    auto target=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    if (!target) return;
    auto index=FindAttachPoint((NdGameObject*)target,id);
    auto point=GetLocator(sub_07e05f0(target),index).m_pos.m;
    auto& frame=at<BoundFrame>(p,0xd0);
    auto delta=point-frame.GetLocatorWs().m_pos.m;
    if (!(len(offset.m-delta)<2)) return;
    V up=_mm_setr_ps(0,1,0,0);
    auto a=sub_0c6e230(_mm_blend_ps(delta,_mm_setzero_ps(),10),up,true).m;
    auto b=sub_0c6e230(_mm_blend_ps(offset.m,_mm_setzero_ps(),10),up,true).m;
    auto origin=frame.GetLocatorWs().m_pos.m;
    auto relative=rotate(b,loc->m_pos.m-frame.GetLocatorWs().m_pos.m,true);
    auto q=product(conjugate(b),loc->m_rot.m);
    loc->m_pos=rotate(a,relative)+origin;
    loc->m_rot=product(a,q);
    auto d=delta+(frame.GetLocatorWs().m_pos.m-loc->m_pos.m);
    auto adjusted=_mm_permute_ps(_mm_blend_ps(d,d-delta+offset.m,2),0x64);
    auto from=sub_0c6e230(adjusted,up,true).m;
    auto to=sub_0c6e230(d,up,true).m;
    loc->m_rot=product(product(loc->m_rot.m,conjugate(from)),to);
}

// @func 0x002a2370
Locator sub_02a2370(void* p,const Locator& loc,const I32* frame,Character* player) {
    if (!at<void*>(p,0)) return loc;
    float amount=strength(player)*g_151a42c;
    auto params=at<void*>(p,0);
    auto prev=sample(at<void*>(params,8),*frame/300.f,amount);
    auto curr=sample(at<void*>(params,0),*frame/300.f,amount);
    float t=sub_09dbeb0(3,sat(((*frame-at<I32>(p,8))/300.f)/fl(params,16)));
    auto q=rotation(t*curr.x+(1-t)*prev.x,t*curr.y+(1-t)*prev.y);
    auto step=sub_0cd19b0(_mm_setr_ps(0,0,0,1),q,_mm_set1_ps(fl(g_15f5110,0x208)));
    auto result=loc;
    result.m_rot=product(loc.m_rot.m,step.m);
    return result;
}

// @func 0x002a39b0
Locator sub_02a39b0(void* p,const Locator& loc,Character* player,float dt) {
    if (!g_158a9a0) return loc;
    float amount=strength(player)*fl(p,16)*g_151a42c;
    fl(p,8)=sub_0bf8320(&fl(p,0),fl(p,8),0,dt,10,.3f);
    fl(p,12)=sub_0bf8320(&fl(p,4),fl(p,12),0,dt,10,.3f);
    auto& frame=at<I32>(p,20);
    frame+=(I32)(dt*300);
    float t=frame/300.f*.25f;
    float y=amount*fl(p,8)*sub_029c400(t*3.14159274f);
    float x=amount*fl(p,8)*sub_029c450((float)((t+.2)*3.1415927410125732));
    auto result=loc;
    result.m_rot=product(loc.m_rot.m,rotation(x,y));
    return result;
}

// @func 0x002a3df0
V sub_02a3df0(void* p,const V& eye,const V& via,const V& rot) {
    auto x=rotate(rot.m,_mm_setr_ps(1,0,0,0));
    auto y=rotate(rot.m,_mm_setr_ps(0,1,0,0));
    auto z=forward(rot.m);
    auto pos=sub_02a40d0(p,(Unk_Camera339::Probes*)ptr(p,0x1770),eye,vec(p,0x17a0),via);
    auto d=pos.m-via.m;
    auto yz=cross(y,z),zx=cross(z,x),xy=cross(x,y);
    auto det=UnkV_Dot3(z,xy);
    auto inv=_mm_rcp_ps(det);
    inv+=inv*(_mm_set1_ps(1)-inv*det);
    return _mm_setr_ps(UnkV_Dot3(yz,d)[0],UnkV_Dot3(zx,d)[0],UnkV_Dot3(xy,d)[0],0)*inv;
}

// @func 0x0029d970
V sub_029d970(void* p,const V& eye,const V& via,const V& rot) {
    auto local=sub_02a3df0(p,eye,via,rot);
    auto& track=at<Unk_02b5a40>(p,0x700);
    if (flag(p,0x6f0)) {
        track.AddPoint(local);
        local=track.sub_02b5d80(GetProcessDeltaTime(),20);
    } else {
        track.sub_02b5a40(local);
        flag(p,0x6f0)=1;
    }
    return rotate(rot.m,local.m)+via.m;
}

// @func 0x0029d2c0
Unk_CameraLocation sub_029d2c0(void* p,void* info) {
    auto player=GetPlayer(word(p,0xf0));
    if (!player || !resolve(p,0xd0) || !flag(p,0x5f0)) return *(Unk_CameraLocation*)info;
    if (flag(info,0x50)) g_158a9a4[word(p,0xf0)]=word(p,0x534);
    if (GetProcessDeltaTime()==0) return *(Unk_CameraLocation*)info;
    fl(p,0x544)=fl(info,0x78);
    float t=fl(info,0x74);
    if (flag(p,0x549) && (t>=fl(p,0x54c) || fl(p,0x554)>t))
        damp(fl(p,0x550),fl(p,0x558),1,20);
    fl(p,0x554)=fl(info,0x74);
    if (!word(g_15f5110,0x228)) word(p,0x564)=0;
    if (!resolve(p,0xd0)) return Unk_CameraLocation();
    auto loc=sub_02a6940(p,at<BoundFrame>(player,0xd0).GetLocatorWs());
    sub_029c8f0(&loc,player,vec(p,0x5c0),word(p,0x564),at<Unk_ProcessHandle>(p,0x568));
    if (word(p,0x53c)!=11 || test(player,0x1160,0x68)) {
        V via=loc.m_pos.m+forward(loc.m_rot.m);
        loc.m_pos=sub_029d970(p,loc.m_pos,via,loc.m_rot);
    }
    if (flag(info,0x50)) {
        int duration=20;
        if (fl(p,0x6b8)>0)
            sub_0bca690(0xbafb6af4,&fl(g_181a770,32),&fl(p,0x6b8),150,&duration,1);
        else if (fl(p,0x6bc)>0) {
            float a=fl(p,0x6bc),f=fl(p,0x1ed0);
            float value=(1-f)*.24f+f*(a<.24f?a:.24f);
            sub_0bca690(0xbafb6af4,&fl(g_181a770,32),&value,150,&duration,1);
        }
    }
    RECON_ASSERT(sub_0c6e5d0(loc.m_rot),"IsNormal(cameraLoc.Rot())",kFile,"UpdateLocation",0x34f);
    RECON_ASSERT(finite3(loc.m_pos.m),"IsFinite(cameraLoc.GetTranslation())",kFile,"UpdateLocation",0x350);
    Unk_CameraLocation out(loc);
    if (fl(info,0x78)>=1) call<void>(ptr(p,0x1d0),24);
    fl(&out,0x40)=fl(p,0x1ed8);
    return out;
}

namespace {
// INFERRED: maximum camera distance of valid NPCs near the screen centre.
inline float focusLimit(void* p,void* settings) {
    Unk_NpcManagerAccess access;
    U32 count=word(access.m_pMgr,0);
    float best=0;
    for (U32 i=0;i<count;++i) {
        auto npc=sub_00c9250(access.m_pMgr,i);
        if (!npc || call<bool>(npc,0x6c0)) continue;
        V pos=at<BoundFrame>(npc,0xd0).GetLocatorWs().m_pos;
        auto obj=(NdGameObject*)npc;
        if (sub_07e27b0(obj) && (flag(sub_07e27b0(obj),0x2d0)&1))
            pos=vec(sub_07e27b0(obj),0);
        else if (auto draw=sub_07e0050(npc)) pos=vec(sub_0acf4e0(draw),0);
        if (!sub_0748160(word(p,0xf0),&pos,0)) continue;
        float x=0,y=0;
        sub_0aad640(sub_0aa82a0(word(p,0xf0)),&x,&y,&pos);
        x-=g_179f820.field_08*.5f;
        y-=g_179f820.field_0c*.5f;
        if (!(sqrtf(x*x+y*y)<fl(settings,40))) continue;
        float d=len(pos.m-sub_074a020(word(p,0xf0)).m_pos.m);
        if (d>best) best=d;
    }
    return best;
}
inline void setting(void* p,int offset,const float* value,float blend) {
    sub_0bca190(&fl(g_1a85e50,word(p,0xf0)*0x1110+offset),value,102,p,blend);
}
}

// @func 0x002a2e20
void sub_02a2e20(void* p) {
    float weight=sub_02a3db0(p);
    auto player=GetPlayer(word(p,0xf0));
    auto item=(ProcessWeaponBase*)resolve(p,0x1f68);
    bool special=item && item->sub_06c14d0();
    if (!flag(p,0x680) || !item || special || !player || !g_15f5110[0x38]) return;
    bool net=g_15dee08[0x32]!=0;
    auto config=(void*)LookupPointer(net ? 0x4e2d008b : 0x59b147d1);
    U32 alt=net ? 0x79f65aec : 0x6e6a1db6;
    float distance=sub_0aaf000();
    auto aim=sub_0510f10(at<void*>(player,0x1090));
    float range=len(aim.m-sub_074a020(word(p,0xf0)).m_pos.m);
    if (g_15f5110[0x11f]) distance=range;
    if (flag(config,0x24)) {
        float limit=focusLimit(p,config);
        float t=sat((weight-.9f)/.1f);
        distance=(1-t)*range+t*distance;
        if (distance<limit) distance=limit;
    }
    bool state=testPlayer(player);
    if (word(p,0x530) && sub_06bf260(word(p,0x530))) {
        bool enabled=item->sub_06c1b40();
        bool use=g_15f5110[3]!=0;
        if (item->sub_06c0c30() && (flag(p,0x1ed4) || (!state && (enabled || use))))
            config=(void*)LookupPointer(alt);
    }
    damp(fl(p,0x1740),fl(p,0x1744),distance,fl(config,0));
    sub_02f0b70(g_158bf10,fl(p,0x1740));
    float d=fl(p,0x1740),start=fl(config,4);
    float ratio=((d>start ? d : start)-start)/(fl(config,12)-start+.001f);
    float width=ratio*fl(config,16)+(1-ratio)*fl(config,8);
    float slope=tanf(ratio*1.570296287536621f);
    float nearD=d>width ? d-width : 0;
    float farD=d+width*(slope>1 ? slope : 1);
    float values[]={nearD*fl(config,20),nearD,farD,farD*fl(config,24)};
    auto planes=ptr(g_158a980,word(p,0xf0)*16);
    fl(planes,0)=fl(config,28);
    at<U64>(planes,4)=0;
    fl(planes,12)=fl(config,32);
    if (!g_181a770[0x473] || !flag(p,0x548)) return;
    float early=sat(weight*2),late=sat((weight-.5f)*2);
    float one=1,zero=0;
    setting(p,0xcc8,&one,late);
    for (int i=0;i<4;++i)
        setting(p,0xce0+4*i,&fl(g_158a980,word(p,0xf0)*16+4*i),late);
    for (int i=0;i<4;++i) setting(p,0xcf0+4*i,values+i,early);
    setting(p,0xcd0,&one,late);
    for (int i=0;i<3;++i) setting(p,0xcd4+i*4,&zero,late);
    setting(p,0xccc,&one,late);
}

namespace {
inline void storeTarget(void* p,int n,Process* obj) {
    auto& h=at<Unk_ProcessHandle>(p,n);
    h.m_pRec=obj ? obj->m_pHandle : nullptr;
    h.m_id=obj ? obj->field_8c : 0;
}
inline float startAngle(void* p,Character* player,ProcessWeaponBase* item) {
    float angle=45;
    if (item) {
        if (flag(p,0x1ed4) && item->sub_06c4e70()>0) angle=item->sub_06c4e70();
        else {
            angle=item->sub_06c4c70();
            bool state=testPlayer(player);
            if ((item->sub_06c1b40() || g_15f5110[3]) && state) angle=45;
        }
    }
    return fl(p,0x6b4)>0 ? fl(p,0x6b4) : angle;
}
inline float startStrength(void* info) {
    auto params=(void*)LookupPointerOrDefault(0x304c1a60,nullptr);
    if (!params) return 1;
    bool moving=flag(info,0x65);
    if (flag(info,0x66)) return fl(params,moving ? 20 : 8);
    float t=fl(info,0x68);
    int base=moving ? 12 : 0;
    return (1-t)*fl(params,base)+t*fl(params,base+4);
}
}

// @func 0x002a41f0
Unk_CameraBlend sub_02a41f0(CameraControl* p,void* info) {
    U32 screen=p->m_screenIndex;
    auto config=sub_074dce0(sub_0748060(screen),false).m_p;
    auto old=sub_0748420(sub_0748060(p->m_screenIndex),false);
    auto clock=at<void*>(p,0xb0);
    word(p,0x580)=old && word(old,0x30)==0x94d7772d ? word(old,0x580) : word(clock,16);
    word(p,0x578)=word(p,0x57c)=word(clock,16);
    word(p,0x5f4)=word(p,0xe4)=word(info,0x60);
    flag(p,0x6c0)=flag(info,0x64);
    memcpy(ptr(p,0x5f8),LookupPointer(word(p,0x5f4)),0xc8);
    word(p,0x530)=word(info,0x5c);
    auto player=GetPlayer(screen);
    auto item=player ? call<ProcessWeaponBase*>(player,0x718) : nullptr;
    storeTarget(p,0x1f68,(Process*)item);
    p->sub_0742b10(*(Unk_CameraStartInfo*)info);
    flag(p,0x549)=0;
    memset(ptr(p,0x54c),0,16);
    auto focus=resolve(info,0x40);
    flag(p,0x6f0)=word(p,0x55c)=word(p,0x544)=flag(p,0x1ed4)=0;
    storeTarget(p,0xd0,focus);
    flag(p,0xe8)=(flag(p,0xe8)&~8)|(focus?8:0);
    RECON_ASSERT(focus,"pFocusObj",kFile,"CameraStart",0x631);
    vec(p,0x1750)=_mm_setzero_ps();
    word(p,0x534)=g_158a9a4[p->m_screenIndex];
    U32 radius=0;
    if (word(p,0x530)) {
        if (auto def=sub_06bf260(word(p,0x530))) {
            at<void*>(p,0x6e0)=at<void*>(def,0x148);
            word(p,0x6e8)=sub_0a74fc0()->m_frame;
            radius=word(def,0x15c);
            RECON_ASSERT(radius<1000,"radiusX < 1000 && radiusY < 1000",
                         "../../shared/src\\ndlib/render/enemy-focus.h","SetupFocusEnemyOval",0x17);
        }
    }
    word(g_179f5d0,8)=word(g_179f5d0,12)=radius;
    fl(p,0x1ed8)=startAngle(p,player,item);
    word(p,0x1edc)=0;
    auto& dir=vec(p,0x590);
    dir=forward(sub_074a020(p->m_screenIndex).m_rot.m);
    RECON_ASSERT(finite3(dir.m),"IsFinite(m_cameraDir3D)",kFile,"CameraStart",0x660);
    flag(p,0x561)=0;
    auto up=p->vf_240(false);
    dir=unit(dir.m,_mm_setr_ps(0,0,1,0));
    RECON_ASSERT(finite3(dir.m),"IsFinite(m_cameraDir3D)",kFile,"CameraStart",0x664);
    flag(p,0x548)=1;
    float input=0;
    bool same=config==g_1512d48;
    if (same) {
        flag(old,0x548)=0;
        fl(p,0x54c)=sub_02a3db0(old);
        flag(p,0x549)=1;
        if (call<U32>(old,0x2d0)==word(p,0x530)) flag(p,0x1ed4)=call<bool>(old,0x1f0);
        memcpy(ptr(p,0x1fa0),ptr(old,0x1fa0),12);
        word(p,0x57c)=word(old,0x57c);
    } else {
        auto filter=at<void*>(player,lowDifficulty()?0x2348:0x2350);
        Process* target=nullptr;
        V point;
        if (player && sub_029c490(p->m_screenIndex,&point,filter,&target)) {
            sub_029fe60(p,point);
            storeTarget(p,0x1fa0,target);
        } else if (config==g_1512b40) {
            if (sub_029a890(old)) {
                auto from=_mm_setzero_ps()-sub_029a8a0(old).m;
                auto axial=up.m*UnkV_Dot3(up.m,dir.m);
                auto flat=unit(from-up.m*UnkV_Dot3(up.m,from));
                dir=axial+flat*UnkV_SafeSqrt(_mm_set1_ps(1)-UnkV_Dot3(axial,axial));
            } else {
                storeTarget(p,0x1f90,(Process*)old);
                input=fl(old,0x204);
            }
        }
    }
    V base=sub_02a2860(p,nullptr);
    V pos=playerFrame(p,nullptr).m_pos;
    auto aim=ptr(p,0x1d0);
    sub_056b500(aim,p->m_screenIndex,&dir,&pos,{-input,0});
    (void)base;
    sub_074f560();
    word(p,0x53c)=word(info,0x54);
    flag(p,0x1ee0)=word(p,0x1744)=0;
    auto current=GetPlayer(p->m_screenIndex);
    float distance=len(pos.m-sub_0510f10(at<void*>(current,0x1090)).m);
    fl(p,0x1740)=distance;
    sub_02f0b70(g_158bf10,distance);
    bool flip=false;
    if (same) {
        memcpy(ptr(p,0x6c4),ptr(old,0x6c4),24);
        flip=word(old,0x5f4)==word(p,0x5f4) && flag(old,0x6c0)!=flag(p,0x6c0);
    } else fl(p,0x6d4)=startStrength(info);
    if (g_15f5110[0x252]) {
        V point;
        if ((config!=g_1512b10 && config!=g_1512d40) || !sub_028cc00(screen,&point))
            point=sub_0510f10(at<void*>(player,0x1090));
        call<void>(p,0x290,&point,false,true,false);
    }
    float duration=fl((void*)LookupPointer(0xcf42cf2b),8);
    if (player) {
        if (sub_0a7f180((Process*)player,0x2fd87916)) duration=.5f;
        else if (sub_04b07a0(player)) {
            auto h=(Process*)player;
            duration*=g_151dbf8.sub_038d490(0x5e8b3e7b,{h->m_pHandle,h->field_8c},1,nullptr);
        }
    }
    if (fl(p,0x6b0)>=0) duration=fl(p,0x6b0);
    float minTime=item ? item->sub_06c56c0() : 0;
    Unk_CameraBlend result;
    result.m_time.m_value=flip?75:(int)(300*(duration>minTime ? duration : minTime));
    result.m_curve=2;
    memcpy(ptr(p,0x568),g_15f5110+0x218,12);
    word(p,0x564)=word(g_15f5110,0x228);
    if (word(g_15f5110,0x228)) {
        result.m_time.m_value=150;
        result.m_curve=3;
    }
    word(p,0x1f8c)=0;
    if (!same) sub_0571440(aim,result.m_time.m_value/300.f);
    return result;
}

namespace {
inline __m128 flat(__m128 v) { return _mm_blend_ps(v,_mm_setzero_ps(),10); }
inline float dot(__m128 a,__m128 b) { return UnkV_Dot3(a,b)[0]; }
inline int sign(float x) { return x<0 ? -1 : x==0 ? 0 : 1; }
inline float solveAngle(void* context,float a,float b) {
    float fa=sub_02a5820(context,a),fb=sub_02a5820(context,b);
    RECON_ASSERT(sign(fa)!=sign(fb),"Sign(fa) != Sign(fb)",
                 "../../shared/src\\corelib/math/bisection.h","Solve",0x15);
    for (int i=0;i<18;++i) {
        float mid=(a+b)*.5f;
        float value=sub_02a5820(context,mid);
        if (fabsf(value)<.0001f || (b-a)*.5f<.0001f) return mid;
        if (sign(value)==sign(fa)) { fa=value; a=mid; }
        else b=mid;
    }
    return (a+b)*.5f;
}
inline __m128 aimCorrection(__m128 axis,__m128 delta,float offset,bool invert) {
    float ratio=offset/len(delta);
    float a=asinf(ratio<=1 ? (ratio>=-1?ratio:-1) : 1);
    a=(invert ? -a : a)*.5f;
    float s=sub_1085fb0(a,0,0),c=sub_1085fb0(a,1,0);
    auto q=_mm_blend_ps(axis*_mm_set1_ps(s),_mm_set1_ps(c),8);
    q*=UnkV_RsqrtNR(UnkV_Dot4(q,q));
    return rotate(q,unit(delta,_mm_setr_ps(0,0,1,0)));
}
inline __m128 aligned(const Locator& loc,__m128 yaw,__m128 point) {
    return loc.m_pos.m+rotate(yaw,rotate(loc.m_rot.m,point-loc.m_pos.m,true));
}
inline __m128 pivot(void* p,const Locator& ref) {
    auto offset=relativeOffset(p,0x610,true);
    auto frame=playerFrame(p,&ref);
    return frame.m_pos.m+rotate(frame.m_rot.m,offset);
}
}

// @func 0x0029fe60
void sub_029fe60(void* p,const V& target) {
    V up=((CameraControl*)p)->vf_240(false);
    ScopedTempAllocator temp("",0,"");
    Locator ref=playerFrame(p,nullptr);
    auto provider=sub_04b15a0(GetPlayer(word(p,0xf0)));
    auto& dir=vec(p,0x590);
    if (provider) {
        // Find an interval bracketing the horizontal error of the camera projection.
        struct { void* camera; void* provider; V point; } context={p,provider,target};
        float center=wrap(atan2f(dir.m[0],dir.m[2])*57.29578f);
        float lo=center-45,hi=center+45;
        float initial=sub_02a5820(&context,center);
        float left=sub_02a5820(&context,lo),right=sub_02a5820(&context,hi);
        if (sign(left)==sign(right)) return;
        if (sign(initial)==sign(left)) lo=center;
        else if (sign(initial)==sign(right)) hi=center;
        dir=horizontal(solveAngle(&context,lo,hi));
        ref=call<Locator>(provider,0,&dir);
    } else {
        auto body=playerFrame(p,nullptr);
        auto base=sub_02a2860(p,nullptr);
        auto eye=base.m+sub_02a5280(p,nullptr).m;
        auto side=rotate(body.m_rot.m,_mm_setr_ps(-1,0,0,0));
        float distance=dot(eye-body.m_pos.m,side);
        dir=aimCorrection(up.m,flat(target.m-body.m_pos.m),distance,false);
        RECON_ASSERT(finite3(dir.m),"IsFinite(m_cameraDir3D)",kFile,"InitializeForTargetPoint",0x7eb);
    }
    auto frame=playerFrame(p,&ref);
    auto yaw=sub_0c6e0b0(dir);
    auto anchor=aligned(frame,yaw.m,pivot(p,ref));
    auto base=pivot(p,ref);
    auto eye=aligned(frame,yaw.m,base+sub_02a5280(p,nullptr).m);
    auto axis=unit(cross(dir.m,up.m),_mm_setr_ps(1,0,0,0));
    auto vertical=unit(cross(dir.m,_mm_setzero_ps()-axis),up.m);
    float offset=dot(eye-anchor,vertical);
    auto delta=target.m-anchor;
    delta=anchor+(delta-axis*UnkV_Dot3(axis,delta))-anchor;
    dir=aimCorrection(axis,delta,offset,true);
    RECON_ASSERT(finite3(dir.m),"IsFinite(m_cameraDir3D)",kFile,"InitializeForTargetPoint",0x7ff);
    base=pivot(p,ref);
    auto residual=target.m-(base+sub_02a5280(p,nullptr).m);
    float sq=dot(dir.m,dir.m);
    auto projected=sq<.001f ? residual : dir.m*_mm_set1_ps(dot(dir.m,residual)/sq);
    sub_0c84610(2);
    sub_0c84640("Final Error: %f\n",(double)len(residual-projected));
}
