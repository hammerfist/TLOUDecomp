// TU 384, 0x3266f0..0x32a8e6, 16 functions. No source path in image.
// game/menu inferred from TU 382 callers and draw helpers. Agent menu7.
// The first word of the two-word context is passed to the menu renderer.
// UNRESOLVED: original class names and unused arguments of empty routines.
#include "unk/menu-control.h"

// @func 0x003266f0
void sub_03266f0(void* context, void* host)
{
    void** words = static_cast<void**>(context);
    words[0] = host;
    words[1] = nullptr;
}

// @func 0x00326700
void sub_0326700(void*, float, float)
{
    float saved = sub_0ba1150();
    sub_0ba1140(1.f);
    sub_0ba1140(saved);
}

// Forward declaration for the clipped quad renderer.
void sub_0326c30(void* context, void* batch, int mode, const Unk_HudQuad* quad);

// As in the original, +0x14 and the second colour are left unwritten.
static inline void SetCorner(Unk_HudVertex& dst, float x, float y, float u, float v, __m128 color)
{
    dst.m_pos[0] = x;
    dst.m_pos[1] = y;
    dst.m_pos[2] = 0.f;
    dst.m_uv = {u, v};
    dst.m_color0.m = color;
}

// INFERRED: three strips shading the right, bottom and lower-right edges.
// The first SSE argument is overwritten before use.
// @func 0x00327fb0
void sub_0327fb0(void** context, void* batch, const Unk_MenuRect* rect, const Unk_Vec4f* color,
                 float, float dx, float dy, float alpha)
{
    __m128 rgba = UnkR_Load(*color);
    __m128 tint = _mm_blend_ps(rgba, _mm_set1_ps(alpha) * UnkV_Splat3(rgba), 8);
    __m128 clear = _mm_setzero_ps();
    float x = (8.f + rect->x) + 0.f, y = (8.f + rect->y) + 0.f;
    float right = x + (-16.f + rect->w), bottom = y + (-16.f + rect->h);
    float farX = right + dx;
    auto draw = [&](float x0, float y0, float x1, float y1,
                    __m128 a, __m128 b, __m128 c, __m128 d) {
        void* host = *context;
        Unk_HudVertex corners[4];
        SetCorner(corners[0], x0, y0, 0, 0, a);
        SetCorner(corners[1], x1, y0, 0, 0, b);
        SetCorner(corners[2], x1, y1, 0, 0, c);
        SetCorner(corners[3], x0, y1, 0, 0, d);
        Unk_HudQuad quad;
        sub_0af7f30(&quad, corners, corners + 1, corners + 2, corners + 3);
        sub_031c2b0(host, batch, 9, &quad);
    };
    draw(right, y, farX, bottom, tint, clear, clear, tint);
    float farY = bottom + dy;
    draw(x, bottom, right, farY, tint, tint, clear, clear);
    draw(right, farY, farX, bottom, clear, tint, clear, clear);
}

// Single ret. INFERRED: context, window and transition block passed at 0x2fc9a5 (menu4).
// @func 0x00328420
void sub_0328420(void** context, void* batch, const void* params) {}

// @func 0x00328c50
void sub_0328c50(void* context, void* batch, const Unk_MenuRect* rect, uint32_t direction,
                 const Unk_Vec4f* a, const Unk_Vec4f* b, float v0, float v1, int mode)
{
    if (direction > 3)
        return;

    float x = rect->x, y = rect->y;
    float right = x + rect->w, bottom = y + rect->h;
    // Jump table at 0x10cbd70. Cases 0 and 2 start at the second colour.
    bool reverse = (direction & 1) == 0;
    bool horizontal = direction >= 2;
    __m128 start = UnkR_Load(reverse ? *b : *a);
    __m128 end = UnkR_Load(reverse ? *a : *b);
    float first = reverse ? v1 : v0;
    float last = reverse ? v0 : v1;

    Unk_HudVertex corners[4];
    SetCorner(corners[0], x, y, 0, first, start);
    SetCorner(corners[1], right, y, 1, horizontal ? last : first, horizontal ? end : start);
    SetCorner(corners[2], right, bottom, 1, last, end);
    SetCorner(corners[3], x, bottom, 0, horizontal ? first : last, horizontal ? start : end);
    Unk_HudQuad quad;
    sub_0af7f30(&quad, corners, corners + 1, corners + 2, corners + 3);
    sub_0326c30(context, batch, mode, &quad);
}

// @func 0x003290d0
Unk_HudVertex* sub_03290d0(Unk_HudVertex* dst, const Unk_HudQuad* quad, float u, float v, float scale)
{
    const auto* src = quad->m_verts;
    auto interpolate = [u, v](float a, float b, float c, float d) {
        float top = (1.f - u) * a + u * b;
        float bottom = (1.f - u) * d + u * c;
        return (1.f - v) * top + v * bottom;
    };
    for (int i = 0; i < 3; ++i)
        dst->m_pos[i] = interpolate(src[0].m_pos[i], src[1].m_pos[i], src[2].m_pos[i], src[3].m_pos[i]);
    dst->m_uv.x = interpolate(src[0].m_uv.x, src[1].m_uv.x, src[2].m_uv.x, src[3].m_uv.x);
    dst->m_uv.y = interpolate(src[0].m_uv.y, src[1].m_uv.y, src[2].m_uv.y, src[3].m_uv.y);

    __m128 a = src[0].m_color0.m;
    __m128 b = src[3].m_color0.m;
    a += _mm_set1_ps(u) * (src[1].m_color0.m - a);
    b += _mm_set1_ps(u) * (src[2].m_color0.m - b);
    __m128 result = a + _mm_set1_ps(v) * (b - a);
    dst->m_color0.m = _mm_blend_ps(result, _mm_set1_ps(scale) * UnkV_Splat3(result), 8);
    return dst;
}

// @func 0x00329220
void sub_0329220(void* context, void* batch, int index, float alpha, float offset,
                 float x0, float y0, float x1, float y1, float a, float b, float c, float d)
{
    const uint32_t ids[] = {0xfcec3a28, 0xf82d279f, 0xf56e0146, 0xf1af1cf1};
    const float factors[] = {5.f, 2.5f, 7.f, 18.f};
    float k = factors[index];
    Unk_MenuColor color = sub_0374850(ids[index], alpha);
    auto tint = [&](float f) {
        return _mm_setr_ps(color.m[0], color.m[1], color.m[2], f * color.m[3]);
    };
    float u0 = (k / 1280.f) * x0 + offset, u1 = (k / 1280.f) * x1 + offset;
    float v0 = (k * y0) / 1280.f, v1 = (k * y1) / 1280.f;
    Unk_HudVertex vertices[4];
    SetCorner(vertices[0], x0, y0, u0, v0, tint(a));
    SetCorner(vertices[1], x1, y0, u1, v0, tint(b));
    SetCorner(vertices[2], x1, y1, u1, v1, tint(c));
    SetCorner(vertices[3], x0, y1, u0, v1, tint(d));
    Unk_HudQuad quad;
    sub_0af7f30(&quad, vertices, vertices + 1, vertices + 2, vertices + 3);
    sub_0326c30(context, batch, 3, &quad);
}

// Single ret in the image.
// @func 0x0032a270
void sub_032a270() {}

// @func 0x0032a280
void sub_032a280(void* context, void* batch, const Unk_MenuRect* rect, float alpha)
{
    Unk_MenuColor start = sub_0374850(0x6e77efc9, alpha);
    Unk_MenuColor end = sub_0374850(0x6e77efc9, 0.f);
    __m128 solid = _mm_loadu_ps(start.m), clear = _mm_loadu_ps(end.m);
    float x = rect->x, y = rect->y, bottom = y + rect->h;
    Unk_HudVertex vertices[4];
    Unk_HudQuad quad;
    SetCorner(vertices[0], x, y, 0, 0, solid);
    SetCorner(vertices[1], x + 300.f, y, 1, 1, clear);
    SetCorner(vertices[2], x + 300.f, bottom, 1, 1, clear);
    SetCorner(vertices[3], x, bottom, 0, 0, solid);
    sub_0af7f30(&quad, vertices, vertices + 1, vertices + 2, vertices + 3);
    sub_0326c30(context, batch, 9, &quad);

    x = rect->x + rect->w - 300.f;
    y = rect->y;
    bottom = y + rect->h;
    SetCorner(vertices[0], x, y, 0, 1, clear);
    SetCorner(vertices[1], x + 300.f, y, 1, 0, solid);
    SetCorner(vertices[2], x + 300.f, bottom, 1, 0, solid);
    SetCorner(vertices[3], x, bottom, 0, 1, clear);
    sub_0af7f30(&quad, vertices, vertices + 1, vertices + 2, vertices + 3);
    sub_0326c30(context, batch, 9, &quad);
}

// @func 0x0032a570
void sub_032a570(void** context, void* batch, const Unk_MenuRect* rect, float alpha)
{
    Unk_MenuRect box(*rect);
    box.h += 40.f;
    void* host = *context;
    Unk_MenuColorXform first;
    Unk_Vec4 black(_mm_setr_ps(0.f, 0.f, 0.f, alpha));
    auto* style = sub_031aac0(&first, &black);
    Unk_031cd10Params base = {0x18, 0, {}, 0, -1, 0, -1, 1.f};
    sub_031cd10(host, batch, style, &base, &box, 1, 1);

    host = *context;
    Unk_MenuColorXform second;
    Unk_Vec4 tint(UnkR_Load(g_151b7f8.m_a4));
    style = sub_031aac0(&second, &tint);
    Unk_031cd10Params overlay = {0x34, 0, {}, 0, -1, 0, -1, 1.f};
    __builtin_memcpy(&overlay.m_08[3], g_151b7f8.m_d4, 12);
    sub_031cd10(host, batch, style, &overlay, &box, 1, 1);
}

// @func 0x0032a710
void sub_032a710(void** context, void* batch, const Unk_MenuRect* rect, float alpha)
{
    // Both lookups run even though the draw calls use fixed RGB values.
    sub_0374850(0xa8b988ce, alpha);
    sub_0374850(0xd0018013, alpha);

    void* host = *context;
    Unk_MenuColorXform first;
    Unk_Vec4 dark(_mm_setr_ps(.6f, .6f, .6f, alpha));
    auto* style = sub_031aac0(&first, &dark);
    Unk_031cd10Params outer = {0x2f, 0, {}, 0, -1, 0, -1, 1.f};
    sub_031cd10(host, batch, style, &outer, rect, 1, 1);

    host = *context;
    Unk_MenuColorXform second;
    Unk_Vec4 light(_mm_setr_ps(.8f, .8f, .8f, alpha));
    style = sub_031aac0(&second, &light);
    Unk_031cd10Params inner = {0x2f, 0, {}, 0, -1, 0, -1, 1.f};
    Unk_MenuRect inset(rect->x + 4.f, rect->y + 4.f, rect->w - 8.f, rect->h - 8.f);
    sub_031cd10(host, batch, style, &inner, &inset, 1, 1);
}


// @func 0x00326c30
void sub_0326c30(void* context,void* batch,int mode,const Unk_HudQuad* quad)
{
    float range[2];
    __builtin_memcpy(range,(const char*)context+8,8);
    float margin=range[0], end=range[1]+1280.f;
    auto atLeast=[=](float x){return margin+1>x ? margin+1 : x;};
    float edges[]={10.f,.1f*margin,margin,atLeast(end-margin),atLeast(end-.1f*margin),atLeast(end+10)};
    const float weight[]={0,0,1,1,0,0};
    for(int i=0;i<5;i++){
        const auto* q=quad->m_verts;
        float a=q[0].m_pos[0],b=q[1].m_pos[0];
        float x0=b<a?b:a,x1=a>b?a:b;
        float left=edges[i],right=edges[i+1];
        if(x0>right || left>x1) continue;
        float lo=left>x0?left:x0,hi=right<x1?right:x1;
        float u0=(lo-x0)/(x1-x0),u1=(hi-x0)/(x1-x0);
        auto fade=[&](float x){
            float t=(x-left)/(right-left);
            return weight[i+1]*t+weight[i]*(1-t);
        };
        float f0=fade(lo),f1=fade(hi);
        if(a>b){
            float saved=u0;
            u0=1-u1;
            u1=1-saved;
            saved=f0;
            f0=f1;
            f1=saved;
        }
        Unk_HudVertex v[4];
        sub_03290d0(v+0,quad,u0,0,f0);
        sub_03290d0(v+1,quad,u1,0,f1);
        sub_03290d0(v+2,quad,u1,1,f1);
        sub_03290d0(v+3,quad,u0,1,f0);
        Unk_HudQuad band;
        sub_0af7f30(&band,v,v+1,v+2,v+3);
        sub_031c2b0(*(void**)context,batch,mode,&band);
    }
}

// @func 0x00326730
void sub_0326730(void* context,void* batch,const Unk_MenuRect* rect,
                 const Unk_Vec4f* a,const Unk_Vec4f* b,const Unk_Vec4f* c,const Unk_Vec4f* d,
                 float width,bool edges)
{
    auto strip=[&](float left,float right,const Unk_Vec4f* tl,const Unk_Vec4f* tr,
                   const Unk_Vec4f* br,const Unk_Vec4f* bl){
        float top=rect->y,bottom=top+rect->h;
        Unk_HudVertex v[4];
        SetCorner(v[0],left,top,0,0,UnkR_Load(*tl));
        SetCorner(v[1],right,top,0,0,UnkR_Load(*tr));
        SetCorner(v[2],right,bottom,0,0,UnkR_Load(*br));
        SetCorner(v[3],left,bottom,0,0,UnkR_Load(*bl));
        Unk_HudQuad q;
        sub_0af7f30(&q,v,v+1,v+2,v+3);
        sub_0326c30(context,batch,9,&q);
    };
    if(edges){
        strip(rect->x,rect->x+width,a,b,c,d);
        strip(rect->x+rect->w,rect->x+rect->w-width,a,b,c,d);
    }
    strip(rect->x+width,rect->x+rect->w-width,b,b,c,c);
}


static inline void Emit384(void* context,void* batch,int mode,const Unk_HudVertex* v)
{
    Unk_HudQuad q;
    sub_0af7f30(&q,v,v+1,v+2,v+3);
    sub_0326c30(context,batch,mode,&q);
}

// @func 0x00327870
// Soft inset. Vertices wind differently on each of the four sides.
void sub_0327870(void* context,void* batch,const Unk_MenuRect* rect,const Unk_Vec4f* color,
                 float dx,float dy,float opacity)
{
    float l=rect->x,t=rect->y,r=l+rect->w,b=t+rect->h;
    float x=l+dx,y=t+dy,right=(rect->w+dx*-2.f)+x,bottom=(rect->h-(dy+dy))+y;
    auto strip=[&](float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,int mask){
        Unk_HudVertex v[4];
        __m128 rgba=UnkR_Load(*color);
        auto corner=[&](int i,float px,float py){
            __m128 tint=_mm_blend_ps(rgba,rgba*_mm_set1_ps((mask&(1<<i))?opacity:0.f),8);
            SetCorner(v[i],px,py,px*(1.f/128.f),py*10.f/1280.f,tint);
        };
        corner(0,x0,y0);
        corner(1,x1,y1);
        corner(2,x2,y2);
        corner(3,x3,y3);
        Emit384(context,batch,3,v);
    };
    strip(l,t,x,y,x,bottom,l,b,9);
    strip(l,t,r,t,right,y,x,y,3);
    strip(right,y,r,t,r,b,right,bottom,6);
    strip(right,bottom,r,b,l,b,x,bottom,6);
}

// @func 0x00328430
void sub_0328430(void* context,void* batch,const Unk_MenuRect* rect,bool wide,float opacity)
{
    float x=rect->x,y=rect->y,w=rect->w,h=rect->h;
    if(wide)opacity*=.65f;
    auto gradient=[&](float left,float right,float top,float bottom,float alpha0,float alpha1,
                      float u,float v0,float v1){
        Unk_HudVertex v[4];
        __m128 a=_mm_setr_ps(0,0,0,alpha0),b=_mm_setr_ps(0,0,0,alpha1);
        SetCorner(v[0],left,top,0,v0,a);
        SetCorner(v[1],right,top,u,v0,a);
        SetCorner(v[2],right,bottom,u,v1,b);
        SetCorner(v[3],left,bottom,0,v1,b);
        Emit384(context,batch,wide?9:1,v);
    };
    float top=y-(wide?5.f:20.f);
    gradient(x,x+w,top,top+(wide?5.f:20.f),0,wide?opacity*.45f:opacity,1,.25f,0);
    float bottom=y+h;
    gradient(x,x+w,bottom,bottom+(wide?10.f:40.f),wide?opacity*.5f:opacity,0,1,0,.25f);
    if(wide){
        gradient(x+400,(x+w)-400,y-10,(y-10)+10,0,.95f*opacity,0,0,0);
        Unk_MenuRect bar(x,bottom,w,20);
        Unk_Vec4f a={{0,0,0,opacity*.25f}},b={{0,0,0,opacity}},clear={{0,0,0,0}};
        sub_0326730(context,batch,&bar,&a,&b,&clear,&clear,400,true);
    }
}

// @func 0x00329490
// [V] Seven independently tinted panels. First three are 300 units
// across at the edges even when that inverts the middle span.
void sub_0329490(void* context,void* batch,const Unk_MenuRect* rect,float opacity,float offset)
{
    float x=rect->x,y=rect->y,right=x+rect->w,bottom=y+rect->h;
    sub_0329220(context,batch,0,opacity,offset,x,y,x+300,bottom,0,1,1,0);
    sub_0329220(context,batch,0,opacity,offset,x+300,y,right-300,bottom,1,1,1,1);
    sub_0329220(context,batch,0,opacity,offset,right-300,y,right,bottom,1,0,0,1);
    sub_0329220(context,batch,1,opacity,offset,x,y,x+500,bottom,1,0,0,1);
    sub_0329220(context,batch,1,opacity,offset,right-500,y,right,bottom,0,1,1,0);
    float extent=rect->h*.25f;
    extent=extent<150?extent:150;
    sub_0329220(context,batch,2,opacity,offset,x,y,right,y+extent,1,1,0,0);
    sub_0329220(context,batch,2,opacity,offset,x,bottom-extent,right,bottom,0,0,1,1);
}
