// TU 556. Player camera movement and controller input.
// [N] Path and routine names from the assert sites. [V] +0x1b4 camera effect,
// +0x58 local player index. [I] Private parameter layouts and SIMD formulas.
#include "unk/player-carry-strafe.h"
#include "unk/ndlib-io.h"
#include <string.h>

using namespace player_carry;
using V556 = Unk_Vec4;
using Pair556 = Unk_Vec2f;
extern void* vt_014bf028[];
Character* GetPlayer(I32);
bool sub_0aad640(const void*,float*,float*,const V556*);
void* LookupPointerOrDefault(U32,void*);
float sub_0738e40(void*);

namespace {
constexpr char file556[] = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-aiming-machine5.cpp";
using Vec = __m128;
const Vec zero = {0,0,0,0};
float dot(Vec a, Vec b) { return UnkV_Dot3(a,b)[0]; }
Vec unit(Vec v, Vec fallback=zero) { return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback); }
Vec cross(Vec a, Vec b) { return Vec{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0],0}; }
Vec rotate(Vec q, Vec v)
{
    Vec t = cross(q,v);
    return v+_mm_set1_ps(2)*(t*_mm_set1_ps(q[3])+cross(q,t));
}
float clamp(float x, float lo=0, float hi=1) { return __builtin_fminf(hi,__builtin_fmaxf(lo,x)); }
int tick() { return field<int>(sub_0a74fc0(),0x10); }
Character* playerOf(void* p) { return GetPlayer(field<int>(p,0x58)); }
Unk_1639e60& effect(void* p) { return field<Unk_1639e60>(p,0x1b4); }
Unk_AimRecoilBase*& model(void* p) { return field<Unk_AimRecoilBase*>(p,0x20); }
}

// @func 0x0056b030
bool sub_056b030(const void* camera, float* x, float* y, const V556* world)
{
    bool result = sub_0aad640(camera,x,y,world);
    *x = *x/g_179f820.field_08*1280;
    *y = *y/g_179f820.field_0c*720;
    return result;
}

// [V] Both callbacks are single ret instructions.
// @func 0x0056b090
void sub_056b090(void*) {}

// @func 0x0056b0a0
void sub_056b0a0(void*) {}

// @func 0x0056b0b0
void UpdateAiming4Settings(Character* pPlayer, Unk_AimProfile* input, float sensitivity, float scale)
{
    RECON_ASSERT(pPlayer,"pPlayer",file556,"UpdateAiming4Settings",124);
    RECON_ASSERT(sensitivity>=0,"sensitivity >= 0.0f",file556,"UpdateAiming4Settings",125);
    RECON_ASSERT(sensitivity<=1,"sensitivity <= 1.0f",file556,"UpdateAiming4Settings",126);
    U8 settings[0x168];
    memcpy(settings,input,sizeof(settings));
    float factor = scale*((1-sensitivity)*field<float>(settings,0x30)+sensitivity*field<float>(settings,0x34));
    field<float>(settings,0x18) *= factor;
    field<float>(settings,0x1c) *= factor;
    field<float>(settings,0xa4) *= factor;
    field<float>(settings,0xa8) *= factor;
    memcpy((U8*)pPlayer+0x2300,settings,sizeof(settings));
}

// @func 0x0056b390
void sub_056b390(void* p)
{
    field<void**>(p,0) = vt_014bf028+2;
    _mm_storeu_ps((float*)((U8*)p+8),Vec{1,1,0,0});
    model(p) = nullptr;
    field<Vec>(p,0x30) = Vec{0,0,0,1};
    const int clear[] = {0x18,0x40,0x44,0x50,0x54,0xb0,0xb4,0xe0,0xf0,0x11c,0x12c,0x168,0x178,0x190,0x1b0};
    for (int off : clear) field<U32>(p,off) = 0;
    new (&effect(p)) Unk_1639e60;
    field<uint64_t>(p,0x350) = 0;
    field<int>(p,0x358) = 0;
    model(p) = sub_0522450();
    field<Pair556>(p,0x148) = {};
    field<float>(p,0x15c) = 0.25f;
}

// @func 0x0056b4a0
void sub_056b4a0(void* p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    if (!model(p)) return;
    slot<void>(model(p),0x30,delta,lo,hi);
    uintptr_t& addr = field<uintptr_t>(p,0x20);
    if (addr && lo<=addr && addr<hi) addr += delta;
}

// @func 0x0056b500
void sub_056b500(void* p, int index, const V556* dir, const V556* pos, Pair556 input)
{
    field<int>(p,0x58) = index;
    Character* player = GetPlayer(index);
    memset((U8*)p+0xb8,0,0x18);
    field<bool>(p,0xd4) = false;
    field<Pair556>(p,0xd8) = {};
    memcpy((U8*)p+0xf4,(U8*)p+0xb8,0x35);
    field<int>(p,0x12c) = field<int>(p,0xf0);
    field<bool>(p,0x180) = field<bool>(p,0x161) = false;
    field<Pair556>(p,0xb0) = field<Pair556>(p,0x48) = {};
    field<int>(p,0x50) = 0;
    field<V556>(p,0xa0) = field<V556>(p,0x70) = *dir;
    field<V556>(p,0x60) = field<V556>(p,0x90) = *pos;
    field<Pair556>(p,0x140) = {};
    field<Pair556>(p,0x150) = input;
    field<int>(p,0x158) = 0;
    field<Pair556>(p,0x138) = field<Pair556>(player,0x2318);
    field<Pair556>(p,0x184) = {};
    field<bool>(p,0x160) = field<bool>(p,0x18c) = false;
    field<int>(p,0x190) = tick();
    field<int>(p,0x1b0) = tick();
    slot<void>(field<void*>(player,0x1098),0xa0);
    field<Pair556>(p,0x130) = {1,1};
    field<int>(p,0x174) = 0;
    field<uint64_t>(p,0x350) = 0;
    field<int>(p,0x358) = 0;
}

// @func 0x0056d5e0
void sub_056d5e0(void* p) { model(p)->Update(playerOf(p),field<float>(p,0xb8)); }

// @func 0x0056d620
void sub_056d620(void* p) { effect(p).sub_0738850(); }

// @func 0x0056d9d0
void sub_056d9d0(void* p)
{
    V556 pos = field<V556>(p,0x80);
    Unk_ProcessHandle handle;
    save(handle,(Process*)sub_04ab0c0(field<int>(p,0x58)));
    Unk_BoxedValue args[4] = {}, result;
    args[0].m_type = 11;
    sub_0becb40((void**)&args[0],&pos);
    sub_0a71ca0(&result,nullptr,0,0x2e7b2156,handle.m_pRec,handle.m_id,args,args+1,args+2,args+3);
}

struct Unk_Effect556 {
    Pair556 value;
    float a, b;
    bool valid;
};

// @func 0x0056daa0
Unk_Effect556 sub_056daa0(Character* player, void* event, U32 id)
{
    if (!player || (g_15f5110[0x72] && g_15f5110[0x71])) return {};
    auto settings = LookupPointerOrDefault(id,nullptr);
    if (!settings) return {};
    Vec pos = field<BoundFrame>(player,0xd0).GetLocatorWs().m_pos.m;
    Vec other = pos;
    switch (field<U32>(event,0xa4)) {
    case 0: other = field<BoundFrame>(event,0x880).GetLocatorWs().m_pos.m; break;
    case 2: other = field<BoundFrame>(event,0x890).GetLocatorWs().m_pos.m; break;
    case 1:
        if (auto obj = resolve(field<Unk_ProcessHandle>(event,8)))
            other = field<BoundFrame>(obj,0xd0).GetLocatorWs().m_pos.m;
        break;
    }
    Vec q = sub_074a020(field<int>(player,0x27d4)).m_rot.m;
    Vec v = unit(_mm_blend_ps(rotate(q*Vec{-1,-1,-1,1},other-pos),zero,10));
    float scale = sub_0866810(field<Unk_PointCurve*>(settings,0),field<U32>(event,0xb0));
    Unk_ProcessHandle handle;
    save(handle,(Process*)player);
    scale *= g_151dbf8.sub_038d490(0x1e87dc81,handle,1,nullptr);
    return {{-v[0]*scale,-v[2]*scale},field<float>(settings,8),field<float>(settings,12),true};
}

// @func 0x0056dd80
void sub_056dd80(void* p, void* event)
{
    if (auto player = playerOf(p)) {
        auto result = sub_056daa0(player,event,g_15dee08[0x32] ? 0x5e391fd9 : 0xff28f446);
        if (!result.valid) return;
        sub_07507a0(field<int>(p,0x58),result.value,result.a,result.b);
        effect(p).sub_0738e60(result.value,result.a,result.b);
    }
}

// @func 0x00570080
V556 sub_0570080(const V556* a, const V556* b, const V556* point)
{
    Vec line = b->m-a->m;
    return _mm_set1_ps(dot(line,point->m-a->m)/dot(line,line));
}

// @func 0x00570c80
Pair556 sub_0570c80(void* p, void* settings, void* sample, float range)
{
    auto cfg = field<void*>(settings,0x58);
    if (!cfg) return {1,1};
    float a = sub_0866810(field<Unk_PointCurve*>(cfg,8),__builtin_fminf(field<float>(sample,0x70),field<float>(sample,0x100)));
    float b = sub_0866810(field<Unk_PointCurve*>(cfg,0),__builtin_fminf(field<float>(sample,0x80),field<float>(sample,0x110))/range);
    float c = sub_0866810(field<Unk_PointCurve*>(cfg,0x10),field<float>(p,0xc0));
    float scale = 1-a*b*c*field<float>(cfg,0x18);
    return {scale,scale};
}

// [V] Single ret at 0x571170.
// @func 0x00571170
void sub_0571170(void*) {}

// @func 0x00571180
void sub_0571180(void*, float* x, float* y, float exponent)
{
    float len = sqrtf((*x)*(*x)+(*y)*(*y));
    float amount = powf(clamp((len-0.01f)/0.99f),exponent);
    if (len>1.08420217e-19f) { *x /= len; *y /= len; }
    *x *= amount;
    *y *= amount;
}

// @func 0x00571430
float sub_0571430(void* p) { return sub_0738e40(&effect(p)); }

// @func 0x00571440
void sub_0571440(void* p,float value) { field<float>(p,0x15c) = value; }

// @func 0x00571450
void sub_0571450(void* p) { field<Vec>(p,0) = Vec{1,1,0,0}; }

// @func 0x00571460
void sub_0571460(Character* player, void* event)
{
    if (!player) return;
    auto result = sub_056daa0(player,event,g_15dee08[0x32] ? 0x8b9ac05e : 0x01325da2);
    if (result.valid) sub_07507a0(field<int>(player,0x27d4),result.value,result.a,result.b);
}

// @func 0x005714d0
Pair556 sub_05714d0(void* p) { return field<Pair556>(p,0x140); }


void sub_0c84610(U32);
void sub_0c84640(const char*,...);
extern U8 g_15f7708, g_15f7709;

// [I] Remove the two axial dead zones by remapping the angle in each quadrant.
// @func 0x00571260
Pair556 sub_0571260(float x, float y, float horizontal, float vertical)
{
    constexpr float pi = 3.14159274f, half = pi*0.5f;
    float angle = atan2f(y,x);
    float len = sqrtf(x*x+y*y), a, b, low, high;
    if (x<=0 && y>=0) {
        if (angle<0) angle += 2*pi;
        low = half+vertical; high = pi-horizontal;
        a = half; b = pi;
    } else if (x<=0 && y<=0) {
        if (angle>0) angle -= 2*pi;
        low = -pi+horizontal; high = -half-vertical;
        a = -pi; b = -half;
    } else if (x>=0 && y<=0) {
        low = -half+vertical; high = -horizontal;
        a = -half; b = 0;
    } else {
        low = horizontal; high = half-vertical;
        a = 0; b = half;
    }
    float t = clamp((angle-low)/(high-low));
    float result = clamp(a*(1-t)+b*t,a,b);
    return {cosf(result)*len,sinf(result)*len};
}

// @func 0x0056d630
void UpdateInput(void* p, void* pad)
{
    Character* player = playerOf(p);
    RECON_ASSERT(player,"pPlayer",file556,"UpdateInput",0x51a);
    Pair556 move = {sub_0a47260(field<float>(pad,0x10),0.2f,1),
                    sub_0a47260(field<float>(pad,0x14),0.2f,1)};
    int index = field<int>(p,0x58);
    Pair556 raw = field<Pair556>(pad,0x18);
    if (!field<int>(g_156a488,0x33e8+4*index)) raw.x = -raw.x;
    if (field<int>(g_156a488,0x33f0+4*index)) raw.y = -raw.y;
    Pair556 filtered = sub_0571260(raw.x,raw.y,field<float>(player,0x2340)*0.017453292f,
                                  field<float>(player,0x2344)*0.017453292f);
    sub_0571180(p,&filtered.x,&filtered.y,field<float>(player,0x2338));
    memcpy((U8*)p+0xf4,(U8*)p+0xb8,0x35);
    field<int>(p,0x12c) = field<int>(p,0xf0);
    field<Pair556>(p,0xb8) = filtered;
    field<Pair556>(p,0xd8) = move;
    field<float>(p,0xc0) = sqrtf(filtered.x*filtered.x+filtered.y*filtered.y);
    field<float>(p,0xc4) = sqrtf(move.x*move.x+move.y*move.y);
    field<Pair556>(p,0xe4) = raw;
    if (field<float>(p,0xc0)<1.1920929e-7f)
        field<bool>(p,0xd4) = field<float>(p,0xfc)>0;
    if (fabsf(raw.x)>field<float>(player,0x2320)) {
        if (!field<bool>(p,0xec)) {
            field<bool>(p,0xec) = true;
            field<int>(p,0xf0) = tick();
        }
    } else field<bool>(p,0xec) = false;
    if (g_15f7708) {
        sub_0c84610(2); sub_0c84640("Raw Cam x: %f\n",raw.x);
        sub_0c84610(2); sub_0c84640("Raw Cam y: %f\n",raw.y);
    }
    if (g_15f7709) {
        sub_0c84610(2); sub_0c84640("Filtered Cam x: %f\n",filtered.x);
        sub_0c84610(2); sub_0c84640("Filtered Cam y: %f\n",filtered.y);
    }
}

namespace {
Vec axisAngle(Vec axis, float degrees)
{
    float angle = degrees*0.017453292f*0.5f;
    Vec q = axis*_mm_set1_ps(sinf(angle));
    q[3] = cosf(angle);
    return q/_mm_set1_ps(sqrtf(dot(q,q)+q[3]*q[3]));
}
Vec multiply(Vec a, Vec b)
{
    Vec q = a*_mm_set1_ps(b[3])+b*_mm_set1_ps(a[3])+cross(a,b);
    q[3] = a[3]*b[3]-dot(a,b);
    return q;
}
}

// @func 0x0056fb10
void sub_056fb10(const V556* dir, void* camera, float* yaw, float* pitch)
{
    Vec right = field<Vec>(camera,0x200), up = field<Vec>(camera,0x210), forward = field<Vec>(camera,0x220);
    float z = dot(dir->m,forward);
    float x = atan2f(dot(dir->m,right),z)*57.29578f;
    float y = -atan2f(dot(dir->m,up),z)*57.29578f;
    *yaw = x/GetProcessDeltaTime();
    *pitch = y/GetProcessDeltaTime();
    float dx = *yaw*GetProcessDeltaTime(), dy = *pitch*GetProcessDeltaTime();
    Vec q = multiply(axisAngle(up,dx),axisAngle(right,dy));
    if (acosf(dot(rotate(q,forward),dir->m))>0.5f) *yaw = *pitch = 0;
}

// @func 0x0056f980
void sub_056f980(void* p, float* yaw, float* pitch, void* camera,
                 const V556* point, const V556* velocity, bool moving)
{
    Vec predicted = point->m+velocity->m*_mm_set1_ps(GetProcessDeltaTime());
    Vec pos = field<Vec>(p,0x60), next = pos;
    if (moving) next += pos-field<Vec>(p,0x90);
    Vec up = {0,1,0,1};
    V556 a = unit(point->m-pos,up), b = unit(predicted-next,up);
    float x0,y0,x1,y1;
    sub_056fb10(&a,camera,&x0,&y0);
    sub_056fb10(&b,camera,&x1,&y1);
    *yaw = x1-x0;
    *pitch = y1-y0;
}

// @func 0x0056fee0
void sub_056fee0(void* p, float* yaw, float* pitch, void* camera, Unk_Targetable* target)
{
    auto owner = target->sub_07b0b00();
    auto pos = slot<V556>(owner,0x258,0x3664cf97u);
    sub_056f980(p,yaw,pitch,camera,&pos,&target->m_velocity,false);
}


#include "unk/feature.h"
U8 sub_0062b50(I32);
struct Unk_Part556 {
    V556 start, end, screenStart, screenEnd, point, screenPoint, separation, depth, distance;
};
struct Unk_Trace556 { Unk_Part556 a,b; };

namespace {
Unk_TargetManager* targets(void* p)
{
    return (Unk_TargetManager*)(g_1512a18+field<int>(p,0x58)*0x43a0);
}
const Unk_TargetRecord* record(void* p, Unk_Targetable* t)
{
    return (const Unk_TargetRecord*)sub_04b4140((U8*)targets(p),t,false);
}
Unk_Vec3 xyz(Vec v) { return {v[0],v[1],v[2]}; }
Vec project(void* camera, const V556& point)
{
    float x,y;
    sub_056b030(camera,&x,&y,&point);
    return Vec{x,y,0,0};
}
float length(Vec v) { return sqrtf(dot(v,v)); }
}

// @func 0x005714e0
Unk_Part556 sub_05714e0(const V556* a, const V556* b, void* camera, const V556* screen,
                        const V556* origin, const V556* dir)
{
    Unk_Part556 out;
    out.start = *a;
    out.end = *b;
    out.screenStart = project(camera,*a);
    out.screenEnd = project(camera,*b);
    Vec edge = out.screenEnd.m-out.screenStart.m;
    Vec rel = screen->m-out.screenStart.m;
    float len2 = dot(edge,edge);
    float t = len2<1.1920929e-7f ? 0 : clamp(dot(edge,rel)/len2);
    out.screenPoint = out.screenStart.m+edge*_mm_set1_ps(t);
    out.distance = _mm_set1_ps(length(screen->m-out.screenPoint.m));
    Unk_FeatureSeg seg = {xyz(a->m),xyz(b->m)};
    Unk_FeatureSeg ray = {xyz(origin->m),xyz(origin->m+dir->m*_mm_set1_ps(500))};
    Unk_SegSegResult hit;
    sub_08dc430(&hit,&seg,&ray);
    out.separation = _mm_set1_ps(hit.m_dist);
    out.point = a->m+(b->m-a->m)*_mm_set1_ps(hit.field_00);
    out.depth = _mm_set1_ps(length(out.point.m-origin->m));
    return out;
}

// @func 0x005707c0
Unk_Trace556 sub_05707c0(void* p, Unk_Targetable* target, void* camera, Pair556 screen)
{
    V556 a = target->m_spots[1].m_pos, b = target->m_spots[2].m_pos, c = target->m_spots[10].m_pos;
    if (auto rec = record(p,target)) {
        V556 up = field<V556>(camera,0x210);
        float lo=3.40282346e38f, hi=-lo;
        for (int i=0; i<rec->m_numSpots; ++i) {
            U8 index = rec->m_spots[i];
            float h = dot(up.m,target->m_spots[index<=14 ? index : 0].m_pos.m);
            lo = __builtin_fminf(h,lo);
            hi = __builtin_fmaxf(h,hi);
        }
        float h0=dot(up.m,a.m), h1=dot(up.m,b.m), h2=dot(up.m,c.m);
        V556 top = a.m+up.m*_mm_set1_ps(hi-h0);
        V556 bottom = b.m+up.m*_mm_set1_ps(lo-h1);
        V556 x=a,y=b,z=c;
        sub_0924c90(top,up,b,a,h0<h1 ? &y : &x,nullptr);
        sub_0924c90(bottom,up,a,b,h0<h1 ? &x : &y,nullptr);
        sub_0924c90(bottom,up,b,c,h2<h1 ? &z : &y,nullptr);
        a=x; b=y; c=z;
    }
    V556 point = Vec{screen.x,screen.y,0,0};
    auto origin = &field<V556>(p,0x60);
    auto dir = &field<V556>(p,0x70);
    return {sub_05714e0(&a,&b,camera,&point,origin,dir),sub_05714e0(&b,&c,camera,&point,origin,dir)};
}

static float curveWeight(void* cfg, const Unk_Trace556* trace, float range, float input)
{
    auto& a = trace->a;
    auto& b = trace->b;
    float x = sub_0866810(field<Unk_PointCurve*>(cfg,8),__builtin_fminf(a.depth.m[0],b.depth.m[0]));
    float y = sub_0866810(field<Unk_PointCurve*>(cfg,0),__builtin_fminf(a.distance.m[0],b.distance.m[0])/range);
    float z = sub_0866810(field<Unk_PointCurve*>(cfg,16),input);
    return x*y*z*field<float>(cfg,0x18);
}

// @func 0x00570d30
Pair556 sub_0570d30(void* p, void* cfg, const V556* screen, const Unk_Trace556* trace,
                    float range, float x, float y, Pair556 input, Pair556 other)
{
    Pair556 out = {};
    auto current = field<Pair556>(p,0x140);
    auto prev = field<Pair556>(p,0x148);
    auto offset = field<Pair556>(p,0x184);
    if (auto curve = field<void*>(cfg,0x60)) {
        float t = curveWeight(curve,trace,range,fabsf(field<float>(p,0xd8)));
        out = {t*other.x,t*other.y};
    }
    if (auto curve = field<void*>(cfg,0x70)) {
        float t = curveWeight(curve,trace,range,field<float>(p,0xc0));
        out.x += (input.x-out.x)*t;
        out.y += (input.y-out.y)*t;
    }
    if (auto curve = field<void*>(cfg,0x68)) {
        bool onlyX = field<bool>(curve,0x1c);
        float weight = curveWeight(curve,trace,range,onlyX ? fabsf(field<float>(p,0xb8)) : field<float>(p,0xc0));
        float dx = screen->m[0]-x, dy = screen->m[1]-y;
        float ax = atan2f(-dx,1229.42859f), ay = atan2f(dy,1229.42859f);
        float dot = ax*(current.x-prev.x-offset.x)+ay*(current.y-prev.y-offset.y);
        float dt = GetProcessDeltaTime();
        float speed = weight*0.017453292f;
        float sx = __builtin_fminf(speed,fabsf(ax/dt)/GetProcessDeltaTime());
        float sy = __builtin_fminf(speed,fabsf(ay/dt)/GetProcessDeltaTime());
        if (dot<0) {
            out.x += dx>0 ? -sx : dx<0 ? sx : 0;
            if (!onlyX) out.y += dy>0 ? sy : dy<0 ? -sy : 0;
        }
    }
    return out;
}

// @func 0x00570100
Unk_Targetable* sub_0570100(void* p, U32 count, Unk_Targetable** list,
                            const Unk_TargetWeightSettings* settings, void* camera,
                            const V556* screen, Unk_ProcessHandle previous)
{
    Vec stick = Vec{field<float>(p,0xb8),field<float>(p,0xbc),0,0};
    if (!field<bool>(p,0x161) && length(stick)<=-1) return nullptr;
    Vec direction = unit(stick);
    V556 pixel = Vec{screen->m[0]*g_179f820.field_08/1280,screen->m[1]*g_179f820.field_0c/720,screen->m[2],screen->m[1]};
    float best = 400;
    Unk_Targetable* result = nullptr;
    for (U32 i=0; i<count; ++i) {
        auto target = list[i];
        auto rec = record(p,target);
        auto owner = target->sub_07b0b00();
        int index = field<int>(p,0x58);
        if (owner && !g_1645f10.sub_07ce550(field<U8>(owner,0x178),sub_0062b50(index))) continue;
        if (!rec) continue;
        float score = targets(p)->sub_04b8930(rec,target,settings,camera,pixel,pixel);
        if (!(score>0)) continue;
        float yaw,pitch;
        sub_056fee0(p,&yaw,&pitch,camera,target);
        if (g_15ea780[0x50*index+0x3f]) {
            sub_0c84610(2); sub_0c84640("Input Dir %f %f\n",direction[0],direction[1]);
            sub_0c84610(2); sub_0c84640("Target speed %f %f\n",yaw,pitch);
            sub_0c84610(2); sub_0c84640("movingTargetScore %f\n",score);
        }
        V556 world = slot<V556>(owner,0x258,0x3664cf97u);
        if (g_15dee08[0x32] && dot(world.m-field<Vec>(camera,0x230),field<Vec>(camera,0x220))<=1.5f) continue;
        float x,y;
        if (!sub_056b030(camera,&x,&y,&world)) continue;
        float value = length(Vec{x,y,0,0}-screen->m);
        if (field<U32>(owner,0x8c)==previous.m_id) value -= 35;
        if (value<best) { best=value; result=target; }
    }
    return result;
}


struct Unk_RenderCamera;
struct Unk_Vec4f;
struct Unk_TypeRecord;
bool sub_0bebb00(const Unk_TypeRecord*, U32);
void* sub_0aa82a0(U32);
void sub_0aa8850(Unk_RenderCamera*);
void sub_0aab3f0(Unk_RenderCamera*,const Unk_Vec4f*,const Unk_Vec4f*,const Unk_Vec4f*,bool,float,float,float,float);
void* sub_04a1310(Character*);
extern U8 g_179f5d0[];
extern float g_15202dc;
int32_t sub_0aaef10(U8*,int64_t*);

namespace {
bool projectViews(void* p, void* camera, Pair556& before, Pair556& now)
{
    Vec distance = _mm_set1_ps(g_15202dc);
    V556 prev = field<Vec>(p,0x90)+distance*field<Vec>(p,0xa0);
    V556 next = field<Vec>(p,0x60)+distance*field<Vec>(p,0x70);
    bool ok = sub_056b030(camera,&before.x,&before.y,&prev);
    return sub_056b030(camera,&now.x,&now.y,&next) && ok;
}
void debugValue(const char* fmt,float value)
{
    sub_0c84610(2);
    sub_0c84640(fmt,value);
}
void stepScale(float& value, float target)
{
    float dt = GetProcessDeltaTime();
    if (target>value) value = __builtin_fminf(value+dt,target);
    else value = __builtin_fmaxf(value-20*dt,target);
}
void stepOffset(float& value, float target)
{
    float limit = __builtin_fmaxf(0,2000*GetProcessDeltaTime());
    value += clamp(target-value,-limit,limit);
}
}

// @func 0x0056f330
void UpdateMarkTarget(void* p, void* camera)
{
    auto& marked = field<Unk_ProcessHandle>(p,0x350);
    save(marked,nullptr);
    auto player = playerOf(p);
    RECON_ASSERT(player,"pPlayer",file556,"UpdateMarkTarget",0x45b);
    if (!player) return;
    Pair556 old, now;
    if (!projectViews(p,camera,old,now)) return;
    Unk_Targetable* list[255];
    U32 count = targets(p)->GetAllTargets(list,255,false);
    float best = 3.40282346e38f;
    Unk_Targetable* selected = nullptr;
    for (U32 i=0; i<count; ++i) {
        auto t = list[i];
        if (!record(p,t)) continue;
        auto owner = t->sub_07b0b00();
        if (!owner || !g_1645f10.sub_07ce550(field<U8>(owner,0x178),sub_0062b50(field<int>(p,0x58)))) continue;
        auto joint = slot<V556>(owner,0x258,0x3664cf97u);
        float x,y;
        if (!sub_056b030(camera,&x,&y,&joint)) continue;
        float dist = length(Vec{x-old.x,y-old.y,0,0});
        if (dist<best) { best=dist; selected=t; }
    }
    if (!selected) return;
    Process* owner = selected->sub_07b0b00();
    Vec first;
    float distance;
    if (sub_0bebb00(field<Unk_TypeRecord*>(owner,0x38),0xc7730e56)) {
        auto a = selected->m_spots[0].m_pos;
        V556 point = Vec{now.x,now.y,0,0};
        auto part = sub_05714e0(&a,&a,camera,&point,&field<V556>(p,0x60),&field<V556>(p,0x70));
        first = part.start.m;
        distance = part.distance.m[0];
    } else {
        if (!owner) return;
        auto trace = sub_05707c0(p,selected,camera,now);
        first = trace.a.start.m;
        distance = __builtin_fminf(trace.a.distance.m[0],trace.b.distance.m[0]);
    }
    float range = field<float>(camera,0x244)/length(first-field<Vec>(camera,0x230));
    if (sub_0866810(field<Unk_PointCurve*>(player,0x2460),distance/range)>0) save(marked,owner);
}

// [I] Four pointers follow the packed targeting settings at +0x58.
struct Unk_Weights556 {
    Unk_TargetWeightSettings settings;
    U8 extra[0x30];
    void* curves[4];
};
static_assert(offsetof(Unk_Weights556,curves)==0x58,"curve table");
static void initWeights(Unk_Weights556& w, Character* player, bool moving, bool turning)
{
    U8* dst = (U8*)&w;
    auto src = (U8*)player;
    memcpy(dst,src+0x23a0,4);
    memcpy(dst+4,src+0x239c,4);
    memcpy(dst+8,src+0x23d8,4);
    memcpy(dst+12,src+0x23d4,4);
    memcpy(dst+0x10,src+0x23ac,0x10);
    memcpy(dst+0x24,src+0x23d0,4);
    memcpy(dst+0x28,src+0x23c0,0x10);
    memcpy(dst+0x38,src+0x2400,0x17);
    memcpy(dst+0x50,src+0x2418,4);
    if (moving && src[0x23dc]) {
        memcpy(dst,src+0x23e4,4);
        memcpy(dst+4,src+0x23e0,4);
        memcpy(dst+8,src+0x23fc,4);
        memcpy(dst+12,src+0x23f8,4);
        memcpy(dst+0x10,src+0x23f0,8);
        memcpy(dst+0x18,src+0x23e8,8);
        if (turning) {
            w.settings.m_18 += 0.5f*field<float>(player,0x23b4);
            w.settings.m_1c += 0.5*field<float>(player,0x23b8);
        }
    }
    for (int i=0; i<4; ++i)
        if (src[0x2358+i*16]) w.curves[i] = field<void*>(player,0x2360+i*16);
}

// @func 0x0056e340
void sub_056e340(void* p, void*, void* camera)
{
    auto player = playerOf(p);
    RECON_ASSERT(player,"pPlayer",file556,"CalculateVelocityForNextFrame",0x353);
    Pair556 old, now;
    if (!projectViews(p,camera,old,now)) return;
    V556 before = Vec{old.x,old.y,0,0}, center = Vec{now.x,now.y,0,0};
    int frame = tick();
    void* definition = player ? sub_04a1310(player) : nullptr;
    U32 radius = definition ? field<U32>(definition,0x15c) : 0;
    RECON_ASSERT(radius<1000,"radiusX < 1000 && radiusY < 1000","../../shared/src\\ndlib/render/enemy-focus.h","SetupFocusEnemyOval",23);
    field<U32>(g_179f5d0,8) = field<U32>(g_179f5d0,12) = radius;
    auto& speed = field<Pair556>(p,0x138);
    speed = field<Pair556>(player,0x2318);
    auto flags = g_15ea780+field<int>(p,0x58)*0x50;
    if (field<bool>(p,0xec)) {
        float elapsed = (frame-field<int>(p,0xf0))/300.f-field<float>(player,0x2324);
        float factor = 1+clamp(elapsed/field<float>(player,0x232c))*(field<float>(player,0x2328)-1);
        speed.x *= factor;
        if (flags[0x3f]) {
            debugValue("Edge duration: %f\n",elapsed);
            debugValue("maxSpeed Factor: %f\n",factor);
            debugValue("max yaw Speed: %f\n",speed.x);
        }
    }
    int visible = sub_0aaef10(g_179f5d0,nullptr);
    if (field<bool>(player,0x245d)) {
        sub_0c84610(2);
        sub_0c84640("GetFocusEnemyVisiblePixelNumber() %d\n",visible);
    }
    Unk_Targetable* list[255];
    U32 count = field<bool>(player,0x2416) ? targets(p)->GetAllTargets(list,255,false)
        : targets(p)->sub_04b7a70(list,255,false,false);
    Unk_Weights556 cfg = {};
    initWeights(cfg,player,field<float>(p,0xc4)!=0,field<float>(p,0xc0)!=0);
    save(field<Unk_ProcessHandle>(p,0x350),nullptr);
    U32& last = field<U32>(p,0x174);
    Unk_ProcessHandle previous = {};
    previous.m_id = last;
    auto selected = sub_0570100(p,count,list,&cfg.settings,camera,&before,previous);
    field<bool>(p,0x161) = selected!=nullptr;
    Pair556 scale = {1,1}, offset = {};
    if (selected) {
        auto owner = selected->sub_07b0b00();
        auto trace = sub_05707c0(p,selected,camera,now);
        if (!flags[0x3d]) {
            float range = field<float>(camera,0x244)/length(trace.a.start.m-field<Vec>(camera,0x230));
            field<bool>(p,0x160) = true;
            if (owner) last = field<U32>(owner,0x8c);
            V556 up = Vec{0,1,0,0}, a = zero, b = zero;
            V556 ta = sub_0924c90(center,up,trace.a.screenStart,trace.a.screenEnd,&a,nullptr);
            V556 tb = sub_0924c90(center,up,trace.b.screenStart,trace.b.screenEnd,&b,nullptr);
            bool first = fabsf(now.y-a.m[1])<fabsf(now.y-b.m[1]);
            auto& part = first ? trace.a : trace.b;
            V556 point = part.start.m+(part.end.m-part.start.m)*_mm_set1_ps(clamp(first ? ta.m[0] : tb.m[0]));
            scale = sub_0570c80(p,&cfg,&trace,range);
            Pair556 moving, fixed;
            sub_056f980(p,&moving.x,&moving.y,camera,&point,&selected->m_velocity,true);
            sub_056f980(p,&fixed.x,&fixed.y,camera,&point,&selected->m_velocity,false);
            offset = sub_0570d30(p,&cfg,first ? &a : &b,&trace,range,now.x,now.y,moving,fixed);
        }
        field<Pair556>(p,8) = scale;
        field<Pair556>(p,0x10) = offset;
        field<int>(p,0x18) = frame;
    } else {
        last = 0;
        float t = clamp((frame-field<int>(p,0x18))/300.f/0.4f);
        auto s = field<Pair556>(p,8), v = field<Pair556>(p,0x10);
        scale = {1-t+s.x*t,1-t+s.y*t};
        offset = {(1-t)*v.x,(1-t)*v.y};
    }
    stepScale(field<float>(p,0x130),scale.x);
    stepScale(field<float>(p,0x134),scale.y);
    stepOffset(field<float>(p,0x184),offset.x);
    stepOffset(field<float>(p,0x188),offset.y);
    speed.x *= field<float>(p,0x130);
    speed.y *= field<float>(p,0x134);
}

// @func 0x0056de20
void UpdatePlayerAiming(void* p, const Locator* loc, void*, const V556* rotation)
{
    field<Vec>(p,0xa0) = rotate(rotation->m,field<Vec>(p,0xa0));
    field<Vec>(p,0x80) = rotate(rotation->m,field<Vec>(p,0x80));
    field<V556>(p,0x60) = loc->m_pos;
    field<Vec>(p,0x70) = rotate(loc->m_rot.m,Vec{0,0,1,0});
    alignas(16) U8 copy[0x290];
    memcpy(copy,sub_0aa82a0(0),0x288);
    auto camera = (Unk_RenderCamera*)copy;
    RECON_ASSERT(!copy[0x274],"realCamera.m_userDefinedMatrices == false",file556,"UpdatePlayerAiming",0x2bb);
    V556 up = rotate(loc->m_rot.m,Vec{0,1,0,0});
    sub_0aab3f0(camera,(Unk_Vec4f*)( (U8*)p+0x60),(Unk_Vec4f*)((U8*)p+0x70),(Unk_Vec4f*)&up,false,
                field<float>(copy,0x248),field<float>(copy,0x24c),field<float>(copy,0x244),field<float>(copy,0x240));
    sub_0aa8850(camera);
    sub_056e340(p,nullptr,camera);
    UpdateMarkTarget(p,camera);
    field<Vec>(p,0x90) = field<Vec>(p,0x60);
    field<Vec>(p,0xa0) = field<Vec>(p,0x70);
}


void* sub_06c1070(void*);
extern float g_151a42c;
extern U8 g_15f770a, g_15f770b;
extern float g_15f7710,g_15f7714;

namespace {
// [I] The phase and amplitude describe the additional animation oscillation.
void updateSway(void* p, Character* player, void* def, bool alternate)
{
    Pair556& sway = field<Pair556>(p,0x148);
    sway = {};
    if (!def || !(field<float>(def,0x134)>0) || sub_04a0870((Process*)player)) return;
    float scale = 1;
    if (auto table = field<float*>(def,0x140)) {
        float speed = length(field<Vec>(player,0x1e90))/field<float>(g_156a488,0x3520);
        if (alternate) table += 2;
        scale = (1-speed)*table[0]+speed*table[1];
    }
    Unk_ProcessHandle handle;
    save(handle,(Process*)player);
    scale *= g_151dbf8.sub_038d490(0xdb3ae0f0,handle,1,nullptr);
    scale *= g_151dbf8.sub_038d490(0x6ed94885,handle,1,nullptr)*g_151a42c;
    float target = scale*field<float>(def,0x134);
    float& phase = field<float>(p,0x48);
    float& amplitude = field<float>(p,0x4c);
    float& velocity = field<float>(p,0x50);
    float dt = GetProcessDeltaTime(), rate = field<float>(def,0x130);
    float x = rate*dt, decay = 1/(1+x+0.48f*x*x+0.235f*x*x*x);
    float diff = amplitude-target, delta = dt*(velocity+rate*diff);
    velocity = decay*(velocity-rate*delta);
    amplitude = target+decay*(diff+delta);
    float ratio = amplitude/field<float>(def,0x134);
    if (!(ratio>0)) return;
    float period = field<float>(def,0x138)/ratio;
    phase += (field<float>(sub_0a74fc0(),0x18)/period)*6.28318548f;
    if (period>0) {
        sway.x = cosf(phase)*amplitude*ratio;
        sway.y = -sinf(2*phase)*amplitude*ratio;
        field<float>(p,0x140) += sway.x;
        field<float>(p,0x144) += sway.y;
    }
}

float elevation(Vec dir, Vec up) { return asinf(clamp(dot(dir,up),-1,1))*57.29578f; }
float azimuth(Vec dir, float sign)
{
    dir = _mm_blend_ps(dir,zero,2);
    dir /= _mm_set1_ps(length(dir));
    return acosf(clamp(dir[2],-1,1))*57.29578f*sign;
}
void limitCamera(void* settings, Vec dir, Vec right, Vec up, Vec& yaw, Vec& pitch)
{
    Vec base = field<Vec>(settings,0x10);
    Vec localUp = rotate(base,Vec{0,1,0,0});
    Vec proposed = rotate(multiply(yaw,pitch),dir);
    float angle = elevation(proposed,localUp);
    float lo = -field<float>(settings,8), hi = field<float>(settings,12);
    if (angle<lo || angle>hi) {
        float previous = elevation(dir,localUp);
        pitch = axisAngle(right,previous-clamp(previous,lo,hi));
    }
    float limit = field<float>(settings,0);
    if (limit<0) return;
    Vec inverse = base*Vec{-1,-1,-1,1};
    Vec local = rotate(inverse,dir);
    float sign = local[0]>0 ? 1.f : -1.f;
    float old = azimuth(local,sign);
    float next = azimuth(rotate(inverse,proposed),sign);
    debugValue("Horizontal Angle %f\n",next);
    if (!(next<limit && next>-limit)) yaw = axisAngle(up,clamp(old,-limit,limit)-old);
}
}

// [I] Direction returned through a hidden vector result. Camera-local rotations
// replace the inlined quaternion products and reciprocal-square-root expansions.
// @func 0x0056b6e0
V556 UpdateCameraDirection(void* p, void* pad, const V556* direction, bool allowSnap, const V556* up, float scale)
{
    Character* player = playerOf(p);
    RECON_ASSERT(player,"pPlayer",file556,"UpdateCameraDirection",0x140);
    sub_056d5e0(p);
    effect(p).sub_0738850();
    alignas(16) U8 camera[0x290];
    memcpy(camera,sub_0aa82a0(0),0x288);
    RECON_ASSERT(!camera[0x274],"testCamera.m_userDefinedMatrices == false",file556,"UpdateCameraDirection",0x14a);
    float fov = 2*atanf(1/field<float>(camera,0x244));
    sub_0aab3f0((Unk_RenderCamera*)camera,(Unk_Vec4f*)((U8*)p+0x60),(Unk_Vec4f*)((U8*)p+0x70),
                (Unk_Vec4f*)up,false,field<float>(camera,0x248),field<float>(camera,0x24c),fov,field<float>(camera,0x240));
    UpdateInput(p,pad);
    targets(p)->sub_04b8170();
    Pair556& speed = field<Pair556>(p,0x140);
    if (field<bool>(p,0x18c)) {
        field<bool>(p,0x18c) = false;
        if (allowSnap) {
            void* target = field<void*>(p,0x198);
            Vec start = field<Vec>(target,0x60), end = field<Vec>(target,0x30);
            Vec delta = start+(end-start)*field<Vec>(p,0x1a0)-field<Vec>(p,0x60);
            speed = {};
            return unit(delta,field<Vec>(p,0x70));
        }
    }
    auto settings = g_15ea780+field<int>(p,0x58)*0x50;
    float edge = field<float>(settings,4), factor = 1;
    if (edge>0) {
        Vec reference = rotate(field<Vec>(settings,0x10),Vec{0,0,1,0});
        float degrees = acosf(clamp(dot(reference,field<Vec>(p,0x70)),-1,1))*57.29578f;
        if (degrees<0) degrees += 360;
        if (degrees<edge) factor += 2*clamp((degrees-edge)/(35-edge));
    }
    float angle = acosf(clamp(fabsf(dot(direction->m,up->m))))*57.29578f;
    float horizontal = 1-0.6f*clamp((angle-35)/-25);
    auto maximum = field<Pair556>(p,0x138);
    if (settings[0x3f]) {
        debugValue("Camera max speed x: %f\n",maximum.x);
        debugValue("Camera max speed y: %f\n",maximum.y);
    }
    Pair556 stick = field<Pair556>(p,0xb8);
    float theta = atan2f(stick.y,stick.x);
    float x = factor*maximum.x*horizontal, y = factor*maximum.y;
    if (g_15f770b) {
        float a = y*cosf(theta), b = x*sinf(theta);
        float rate = x*y/sqrtf(a*a+b*b);
        speed = {stick.x*rate,stick.y*rate};
    } else speed = {stick.x*x,stick.y*y};
    if (settings[0x3f]) {
        float resultAngle = atan2f(speed.y,speed.x);
        sub_0c84610(4); sub_0c84640("Input angle: %f\n",theta*57.29578f);
        sub_0c84610(4); sub_0c84640("SPeed angle: %f\n",resultAngle*57.29578f);
    }
    speed.x = speed.x*scale+field<float>(p,0x184);
    speed.y = speed.y*scale+field<float>(p,0x188);
    auto item = slot<void*>(player,0x718);
    void* def = item ? sub_06c1070(item) : nullptr;
    bool alternate = sub_0472b10((U8*)player+0x2528)[0x88]!=0;
    updateSway(p,player,def,alternate);
    speed.x *= clamp(sinf(angle*0.017453292f),0.05f,1);
    auto& elapsed = field<float>(p,0x158);
    elapsed += GetProcessDeltaTime();
    float duration = field<float>(p,0x15c);
    float blend = duration>0 ? clamp(1-elapsed/duration) : 1;
    auto initial = field<Pair556>(p,0x150);
    speed.x = (1-blend)*speed.x+blend*initial.x;
    speed.y = (1-blend)*speed.y+blend*initial.y;
    float dx = speed.x*GetProcessDeltaTime(), dy = speed.y*GetProcessDeltaTime();
    float gain = 1;
    if (alternate) {
        auto cfg = (float*)LookupPointerOrDefault(g_15dee08[0x32] ? 0x24a2fe5a : 0x4193366a,nullptr);
        if (cfg) gain = *cfg;
    }
    Vec vertical = field<Vec>(camera,0x210), right = field<Vec>(camera,0x200);
    Pair556 effectDelta = field<Pair556>(p,0x340);
    auto& sum = field<Pair556>(p,0x40);
    sum.x += model(p)->vf_10()*gain;
    sum.y += model(p)->vf_18()*gain;
    field<Vec>(p,0x30) = multiply(axisAngle(vertical,-sum.x),axisAngle(right,-sum.y));
    Vec yaw = axisAngle(vertical,dx-model(p)->vf_10()*gain+effectDelta.x);
    Vec pitch = axisAngle(right,dy-model(p)->vf_18()*gain+effectDelta.y);
    if (field<bool>(player,0x2450)) limitCamera(settings,direction->m,right,vertical,yaw,pitch);
    Vec result = rotate(multiply(yaw,pitch),direction->m);
    float h = model(p)->vf_20(), v = model(p)->vf_28();
    field<Vec>(p,0x80) = rotate(multiply(axisAngle(vertical,h),axisAngle(right,v)),result);
    if (g_15f770a) {
        debugValue("Cam speed x: %f\n",speed.x);
        debugValue("Cam speed y: %f\n",speed.y);
    }
    g_15f7710 = speed.x;
    g_15f7714 = speed.y;
    return result;
}
