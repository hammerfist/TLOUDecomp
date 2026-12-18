// TU 386, 0x32c590..0x3350b6 (8 functions). No source-path string.
// Menu helpers [I] from control-clip.cpp calls and neighbouring TUs. Agent menu6.
// The packed value is capped on encode only. Texture dimensions come from one
// texture at a time, never from independent width and height maxima.

#include "unk/game-menu.h"
#include "unk/level.h"
#include "unk/ndlib-gui.h"
#include "unk/startup.h"
#include "unk/game-net.h"
#include "unk/sce-net.h"
#include "unk/save.h"
#include "unk/script.h"
#include "unk/game-hud.h"
#include "unk/menu-host.h"
#include "unk/ndlib-util.h"
#include <math.h>
#include <stdio.h>

// @func 0x0032c590
uint32_t sub_032c590(uint32_t low, uint32_t high)
{
    return (low > 999 ? 999 : low) + (high > 9 ? 9 : high) * 1000;
}

// @func 0x0032c5c0
void sub_032c5c0(uint32_t value, uint32_t* low, uint32_t* high)
{
    *high = value / 1000;
    *low = value % 1000;
}

// @func 0x0032c5e0
Unk_MenuSize sub_032c5e0(const void* pTex)
{
    Unk_MenuSize size(0.0f, 0.0f);
    const auto* set = static_cast<const Unk_TextureCollectionSet*>(pTex);
    if (!set || !GetNumTexturesByIndex(set, 0))
        return size;

    for (uint32_t i = 0; i < GetNumTexturesByIndex(set, 0); ++i) {
        auto** tex = static_cast<void**>(GetTextureByIndex(set, 0, i));
        if (!tex)
            continue;
        // The handle selection is repeated after each descriptor lookup.
        if (sub_0b3fa80(*tex ? tex : tex + 1)->m_width > size.x &&
            sub_0b3fa80(*tex ? tex : tex + 1)->m_height > size.y) {
            // Q14: Complete both descriptor lookups before writing the size.
            const float width = sub_0b3fa80(*tex ? tex : tex + 1)->m_width;
            const float height = sub_0b3fa80(*tex ? tex : tex + 1)->m_height;
            size.x = width;
            size.y = height;
        }
    }

    if (size.x > 0.0f && size.x < 32.0f) {
        size.y *= 32.0f / size.x;
        size.x = 32.0f;
    }
    if (size.y > 0.0f && size.y < 32.0f) {
        size.x *= 32.0f / size.y;
        size.y = 32.0f;
    }
    return size;
}

// Shared inner loop at 0x334a30 and 0x334d70. Only the first colour and
// the position and UV fields are set before the vertex copies.
static inline void DrawIndexedQuads(void* batch, void* ctx, const Unk_MenuSize* origin,
                                   const Unk_Vec4f* color, const Unk_HudVec2* points,
                                   const int32_t* indices, unsigned count, uint64_t mirror)
{
    for (unsigned i = 0; i < count; i += 4) {
        Unk_HudVertex v[4];
        for (unsigned j = 0; j < 4; ++j) {
            int32_t index = indices[i + j];
            Unk_HudVec2 p = points[mirror ? index % 10 : index];
            if ((mirror >> (i + j)) & 1)
                p.x = 12.0f - (p.x + -12.0f);
            v[j].m_pos[0] = p.x + origin->x;
            v[j].m_pos[1] = p.y + origin->y;
            v[j].m_pos[2] = 0.0f;
            v[j].m_uv = {0.0f, 0.0f};
            v[j].m_color0.m = UnkR_Load(*color);
        }
        Unk_HudQuad quad;
        sub_0af7f30(&quad, &v[0], &v[1], &v[2], &v[3]);
        sub_031c2b0(ctx, batch, 9, &quad);
    }
}

// @func 0x00334980
void sub_0334980(Unk_032c7a0*, void* batch, void* ctx, const Unk_MenuSize* origin,
                 const Unk_Vec4f* color)
{
    static const Unk_HudVec2 points[] = {
        g_10cc260[0], g_10cc260[1], g_10cc260[2], g_10cc260[3],
        g_10cc260[4], g_10cc260[5], g_10cc260[6], g_10cc260[7],
        g_10cc110[0], g_10cc110[1]
    };
    DrawIndexedQuads(batch, ctx, origin, color, points, g_10cc3f0, 48, 0xccccccfff000ULL);
}

// @func 0x00334ce0
void sub_0334ce0(Unk_032c7a0* self, void* batch, void* ctx, const Unk_MenuSize* origin,
                 const Unk_Vec4f* color)
{
    sub_0334980(self, batch, ctx, origin, color);
    static const Unk_HudVec2 points[] = {
        g_10cc2a0[0], g_10cc2a0[1], g_10cc2a0[2], g_10cc2a0[3],
        g_10cc2a0[4], g_10cc2a0[5], g_10cc2a0[6], g_10cc2a0[7]
    };
    DrawIndexedQuads(batch, ctx, origin, color, points, g_10cc4b0, 8, 0);
}

// @func 0x00334ef0
void sub_0334ef0(Unk_032c7a0*, void* batch, void* ctx, const Unk_MenuRect* rect,
                 const Unk_Vec4f* color)
{
    const float scaled = rect->h * 0.4f;
    const float width = scaled < 16.0f ? scaled : 16.0f;
    const float inset = width * -0.5f;
    const float delta = inset + inset;
    Unk_MenuRect r(rect->x - inset, rect->y - inset, delta + rect->w, delta + rect->h);
    Unk_MenuBorder border;
    border.m_index = 16;
    border.m_color = *color;
    border.m_width = width;
    border.m_u = (r.x * r.y) / 128000.0f;
    border.m_scale = 1.0f / 1024.0f;
    border.m_2c = 0.0f;
    sub_031daa0(ctx, batch, &border, &r, 0.0f);

    r.x -= inset;
    r.y -= inset;
    r.w += delta;
    r.h += delta;
    const Unk_HudVec2 start = {r.x, r.y}, end = {r.x + r.w, r.y + r.h};
    const Unk_HudVec2 uv0 = {0, 0}, uv1 = {1, 1};
    const Unk_Vec4f white = {{1, 1, 1, 1}};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &start, &end, color, color, &uv0, &uv1, &white);
    sub_031c2b0(ctx, batch, 9, &quad);
}


// @func 0x0032c7a0
// Measure text, texture sets, and fixed-size menu artwork. The cases
// below follow the 54-entry table at 0x10cc130. Some entries deliberately
// ignore bounds or scale, and unmatched types keep the input size.
void sub_032c7a0(Unk_032c7a0* p, const Unk_031cd10Params* src, const char* text,
                 const Unk_MenuSize* bounds, const Unk_MenuRect* clip, float factor)
{
    p->params = *src;
    p->text = text;
    float scale = p->scale = factor * .8f * src->m_28;
    p->m_size = *bounds;
    p->texture = nullptr;
    p->fade = 1.f;
    p->clip = *clip;
    p->overflow = 0;
    p->m_68 = 0;
    p->m_6c = 0;
    auto& size = p->m_size;
    auto fit = [&](float w, float h) {
        if (w > bounds->x) {
            h *= bounds->x / w;
            w = bounds->x;
        }
        if (h > bounds->y) {
            w *= bounds->y / h;
            h = bounds->y;
        }
        size = Unk_MenuSize(w,h);
    };
    auto& data = p->params;
    switch (data.m_00) {
    case 0: size = {0,0}; break;
    case 1: {
        Unk_HudTextParams t;
        unsigned flags = data.m_08[2];
        t.m_34 = (0x14 ^ ((flags & 1) << 4) ^ ((flags >> 2) & 2))
                 | ((flags >> 1) & 1) | ((flags & 4) << 1);
        t.m_28 = ~0u;
        t.m_00[0] = t.m_00[1] = 0;
        float limit = 1.f + bounds->x;
        t.m_94[0] = (flags & 3) ? limit : 9999999.f;
        t.m_94[1] = 99999.f;
        t.m_30 = 1;
        t.m_20[0] = t.m_20[1] = scale;
        sub_0bae030(&t,text);
        size = {t.m_94[0],t.m_94[1]};
        if (size.x > limit) {
            p->overflow = (size.x-limit)+1.f;
            data.m_08[2] |= 0x10;
        }
        break;
    }
    case 2: size = {32,8}; break;
    case 3: case 4: {
        const uint8_t* image;
        __builtin_memcpy(&image,data.m_08,sizeof(image));
        if (!image || !image[0x10] || !*(const uint64_t*)image) {
            size = {0,0};
            break;
        }
        auto dims = (const uint32_t*)(image+0x14);
        fit(dims[0]*factor,dims[1]*factor);
        break;
    }
    case 5: case 49: {
        if (data.m_00 == 5 && data.m_18 == 1) {
            Level* level = sub_079f680(g_1524a70.field_48,0x4240ef2e);
            p->fade = 0;
            if (level && sub_079bb70(level)) {
                int32_t frames;
                sub_079d7a0(&frames,level);
                float t = (float)frames/300.f;
                p->fade = t < 0 ? 0 : (t > 1 ? 1 : t);
            }
        }
        Unk_HudTexRef ref;
        __builtin_memcpy(&ref.m_table,&data.m_08[3],8);
        ref.m_index = data.m_1c;
        void* texture = sub_0af6920(ref);
        if (data.m_00 == 5 && (data.m_08[2] & 0x180)) {
            p->texture = texture;
            break;
        }
        if (data.m_00 == 49) p->texture = texture;
        size = sub_032c5e0(texture);
        if (size.x != 0) {
            p->texture = texture;
            fit(size.x*scale,size.y*scale);
        }
        break;
    }
    case 6: size.y = scale*10; break;
    case 7: size = {28,15}; break;
    case 8: case 19: size = {scale*48,scale*48}; break;
    case 10: size = {1024,256}; break;
    case 11: size.x = scale+.5f; break;
    case 12: size.y = 2; break;
    case 13: case 16: break;
    case 17: size = {128,128}; break;
    case 18: size = {1280,720}; break;
    case 20: fit(scale*100,scale*100); break;
    case 21: case 50: size = {24,24}; break;
    case 22: size = {24,38}; break;
    case 23: size = {520,130}; break;
    case 29: fit(100,96); break;
    case 34: fit(40,20); break;
    case 36: {
        auto record = (const uint8_t*)sub_03eb400(data.m_08[2]);
        if (record) {
            auto dims = (const float*)(record+0x1c);
            fit(dims[0]*scale,dims[1]*scale);
        } else size = {0,0};
        break;
    }
    case 37: size = {16,16}; break;
    case 38: fit(56,28); break;
    case 39: fit(scale*420,scale*256); break;
    case 40: size = {600,400}; break;
    case 41: fit(256,256); break;
    case 42: fit(440,306); break;
    case 43: fit(scale*500,scale*500); break;
    case 44: fit(scale*256,scale*128); break;
    case 45: size.y = scale*20; break;
    case 46: size = {256,64}; break;
    case 53: fit(scale*512,scale*256); break;
    default:
        if (data.m_00-55u <= 2001u) fit(scale*512,scale*256);
        break;
    }
}


static inline Unk_Vec4f Tint386(uint32_t color, float fade=1.f)
{
    const float k=1.f/255.f;
    return {{(color&255)*k, ((color>>8)&255)*k, ((color>>16)&255)*k, ((color>>24)*k)*fade}};
}

static inline void Quad386(Unk_HudQuad& q, const Unk_MenuRect& r, const Unk_Vec4f& tint)
{
    Unk_HudVertex corners[4];
    for (int i=0;i<4;i++) {
        auto& v=corners[i];
        bool right=i==1 || i==2, bottom=i>=2;
        v.m_pos[0]=right?r.x+r.w:r.x;
        v.m_pos[1]=bottom?r.y+r.h:r.y;
        v.m_pos[2]=0;
        v.m_uv={float(right),float(bottom)};
        v.m_color0.m=UnkR_Load(tint);
    }
    sub_0af7f30(&q,corners,corners+1,corners+2,corners+3);
}

static inline void Box386(Unk_HudQuad& q, const Unk_MenuRect& r, const Unk_Vec4f& tint,
                          Unk_HudVec2 uv0={0,0}, Unk_HudVec2 uv1={1,1})
{
    Unk_HudVec2 start={r.x,r.y},end={r.x+r.w,r.y+r.h};
    Unk_Vec4f white={{1,1,1,1}};
    sub_0af8000(&q,&start,&end,&tint,&tint,&uv0,&uv1,&white);
}


// @func 0x0032d100
// Artwork dispatch. Separate tables at 0x10cc2e0 and 0x10cc300.
void sub_032d100(Unk_032c7a0* p, void* batch, void* ctx, const Unk_MenuSize* pos,
                 uint32_t rgba, float amount)
{
    Unk_HudQuadState state;
    state.m_batch = batch;
    __builtin_memset(state.pad_08,0,8);
    sub_0af8800(&state.m_textures,nullptr,nullptr,nullptr,nullptr);
    Unk_MenuRect rect(pos->x,pos->y,p->m_size.x,p->m_size.y);
    auto& data = p->params;
    uint32_t color = 0;
    for (unsigned shift=0;shift<32;shift+=8) {
        uint32_t a = (rgba >> shift) & 255;
        uint32_t b = ((uint32_t)data.m_24 >> shift) & 255;
        color |= ((a*b)>>8)<<shift;
    }
    const int kind = data.m_00;
    switch (kind) {
    case 1: {
        if (!p->text) return;
        uint32_t c = sub_0ba13c0(color);
        auto channel = [c](int shift) {
            uint32_t x = (c>>shift)&255;
            return x < 240 ? x : 240;
        };
        uint32_t rgb = (channel(0)<<24) | (channel(8)<<16) | (channel(16)<<8);
        float alpha = (float)channel(24);
        Unk_HudTextParams t;
        unsigned flags = data.m_08[2];
        t.m_34 = ((0x10 ^ ((flags & 1)<<4)) | ((flags >> 2)&2) |
                  ((flags >> 1)&1) | ((flags & 4)<<1) | 0x40);
        t.m_28 = rgb | (uint32_t)alpha;
        t.m_00[0] = pos->x;
        t.m_00[1] = pos->y;
        t.m_94[0] = (flags&11) ? p->m_size.x+1.f : 9999.f;
        t.m_94[1] = 99999.f;
        t.m_30 = 1;
        t.m_20[0] = t.m_20[1] = p->scale;
        t.m_2c = amount;
        __builtin_memcpy(t.m_rows,(const char*)ctx+0x20,64);
        if (p->clip.w != 0) {
            t.m_08[2] = p->clip.x;
            t.m_08[3] = p->clip.x+p->clip.w;
            t.m_18 = p->clip.y;
            t.m_1c = p->clip.y+p->clip.h;
        }
        if (flags&16) {
            if (flags&8) {
                t.m_00[0] += p->overflow;
                t.m_94[0] -= p->overflow;
            } else if (p->clip.w > 0) {
                t.m_94[0] = p->clip.w+1.f;
            }
            if (p->m_6c != 1 && !(flags&64)) {
                t.m_34 |= 0x20;
            } else {
                float extent = p->overflow;
                t.m_94[0] += extent;
                float clock = (float)(int32_t)g_156a480->field_130 / 300.f;
                float phase = fmodf((clock-p->m_68)*20.f,extent+40.f);
                if (phase < 20) {
                    t.m_28 = rgb | (uint32_t)(int)(alpha*phase/20.f);
                } else {
                    if (phase > extent+20) {
                        t.m_28 = rgb | (uint32_t)(int)(alpha*((extent+40)-phase)/20.f);
                        phase = extent+20;
                    }
                    t.m_00[0] -= phase-20.f;
                }
            }
        }
        sub_0baed20(batch,&t,p->text);
        return;
    }

    case 2: {
        char label[32];
        sprintf(label,"%02d",data.m_08[2]);
        auto tex=sub_0af6920(sub_0af54e0(sub_0be8610(0x8db310ef,label,true),1));
        Unk_HudQuad q;
        Quad386(q,rect,Tint386(color));
        sub_0af9680(&state,tex,&q,nullptr);
        return;
    }
    case 3: case 4: {
        void* image;
        __builtin_memcpy(&image,data.m_08,sizeof(image));
        if (!image || (kind==3 && !((const uint8_t*)image)[0x10])) return;
        Unk_HudQuad q;
        Quad386(q,rect,Tint386(color));
        if (kind==3) {
            sub_031d6a0(ctx,batch,image,&q);
        } else {
            sub_031d740(ctx,batch,image,&q);
            for (int i=0;i<4;i++) {
                q.m_verts[i].m_pos[0] += i==1 || i==2 ? 6.f : -6.f;
                q.m_verts[i].m_pos[1] += i>=2 ? 6.f : -6.f;
            }
            sub_0af9680(&state,sub_0af6920(sub_0af54e0(0xbe6d1d4b,1)),&q,nullptr);
        }
        return;
    }
    case 5: case 9: {
        auto tint=Tint386(color,p->fade);
        Unk_HudQuad q;
        if (kind==9) {
            Quad386(q,rect,tint);
            sub_031c2b0(ctx,batch,data.m_08[2],&q);
            return;
        }
        if (!p->texture) return;
        if (data.m_08[2]==0x80) {
            auto size=sub_032c5e0(p->texture);
            if (rect.w>size.x) {
                float dx=(rect.w-size.x)*-.5f;
                rect.x-=dx;
                rect.w+=dx+dx;
            }
            if (rect.h>size.y) {
                float dy=(rect.h-size.y)*-.5f;
                rect.y-=dy;
                rect.h+=dy+dy;
            }
            float u=1,v=1;
            if (rect.w>rect.h) {
                v=rect.h/((rect.w*size.y)/size.x);
                if (v>1) {
                    float d=(v-1)*rect.h;
                    rect.y+=.5f*d;
                    rect.h-=d;
                    v=1;
                }
            } else {
                u=rect.w/((rect.h*size.x)/size.y);
                if (u>1) {
                    float d=(u-1)*rect.w;
                    rect.x+=.5f*d;
                    rect.w-=d;
                    u=1;
                }
            }
            Box386(q,rect,tint,{float(.5-u*.5),float(.5-v*.5)},{float(.5+u*.5),float(.5+v*.5)});
        } else {
            Quad386(q,rect,tint);
            float angle;
            __builtin_memcpy(&angle,&data.m_20,4);
            if (angle!=0) {
                Unk_HudVec2 center={rect.x+.5f*rect.w,rect.y+.5f*rect.h};
                sub_0af8420(&q,&center,angle);
            }
        }
        sub_0af9680(&state,p->texture,&q,nullptr);
        return;
    }

    case 6: {
        auto window=static_cast<Unk_WindowContext*>(batch);
        sub_031c120(ctx,window,&rect,color&0xff000000);
        rect.x+=2;
        rect.y+=2;
        rect.h-=4;
        rect.w=(rect.w-4)*data.m_08[2]/100.f;
        if (rect.w<1) rect.w=1;
        sub_031c120(ctx,window,&rect,color);
        return;
    }
    case 7: {
        auto window=static_cast<Unk_WindowContext*>(batch);
        auto tint=Tint386(color);
        uint32_t back=0;
        for (int i=0;i<4;i++) {
            float value=tint.m[i]*(i==3 ? 1.f : .75f);
            back|=uint32_t(value*255.f)<<(8*i);
        }
        sub_031c120(ctx,window,&rect,back);
        float step=rect.h/5.f;
        uint32_t shadow=uint32_t(.5f*tint.m[3]*255.f)<<24;
        for (int i=0;i<2;i++) {
            Unk_MenuRect bar(rect.x+step,rect.y+step+int(i*2*step+.5f),
                             rect.w-2*step,float(int(step+.5f)));
            sub_031c120(ctx,window,&bar,shadow);
        }
        return;
    }
    case 10: case 17: {
        if (kind==10) rect.y+=80;
        Unk_HudQuad q;
        Box386(q,rect,Tint386(color));
        sub_031c2b0(ctx,batch,kind==10 ? 0 : 2,&q);
        return;
    }
    case 11: case 12: {
        if (kind==11) color=sub_0337960((color>>24)/255.f);
        Unk_HudVec2 start={rect.x,rect.y};
        Unk_HudVec2 end={rect.x+(kind==12 ? rect.w : 0),rect.y+(kind==11 ? rect.h : 0)};
        sub_031c3c0(ctx,batch,&start,&end,color,color);
        return;
    }
    case 13: {
        uint32_t alpha=uint32_t((color>>24)*.25f+.5f);
        uint32_t range=data.m_08[2];
        float w=rect.w-2, h=rect.h-2, span=h-(w+w);
        float x=rect.x+1, y=rect.y+1;
        float start=y+w, top=start+(range&65535)*span/65535.f;
        float end=top+((range>>16)*span/65535.f-1);
        if (!(end<start+span)) end=start+span;
        Unk_MenuRect bar(x,top,w,end-top);
        uint32_t c=(alpha<<24)|0xffffff;
        sub_031c120(ctx,static_cast<Unk_WindowContext*>(batch),&bar,c);
        auto handle=sub_0af54e0(0xf5a0902f,1);
        auto tint=Tint386(c);
        Unk_HudQuad q;
        auto tex=sub_0af6920(handle);
        Box386(q,{x-1,y-1,w+2,w+2},tint);
        sub_0af9680(&state,tex,&q,nullptr);
        tex=sub_0af6920(handle);
        Unk_HudQuad bottom;
        Box386(bottom,{x-1,y+(h-w)-1,w+2,w+2},tint,{1,1},{0,0});
        sub_0af9680(&state,tex,&bottom,nullptr);
        return;
    }
    case 14: case 15: {
        auto handle=sub_0af54e0(0xb8dd28f8,0);
        rect.h*=.5f;
        if (kind==14) rect.y+=rect.h;
        Unk_HudQuad q;
        Box386(q,rect,Tint386(color|0xffffff));
        if (data.m_00==14) {
            Unk_HudVec2 center={rect.x+.5f*rect.w,rect.y+.5f*rect.h};
            sub_0af8420(&q,&center,3.14159274f);
        }
        sub_0af9680(&state,sub_0af6920(handle),&q,nullptr);
        return;
    }
    case 16: {
        auto draw=[&](float offset,uint32_t c) {
            float half=rect.h*.5f;
            for (int side=0;side<2;side++) {
                float x=side ? rect.x+rect.w : rect.x;
                Unk_HudVec2 top={x,rect.y+offset}, bottom={x,rect.y+rect.h+offset};
                Unk_HudVec2 tip={side ? x+half : x-half,rect.y+half+offset};
                sub_031c650(ctx,batch,&top,&bottom,&tip,c);
            }
            Unk_MenuRect box(rect.x,rect.y+offset,rect.w,rect.h);
            sub_031c120(ctx,static_cast<Unk_WindowContext*>(batch),&box,c);
        };
        draw(4,(((color>>24)*64)/255)<<24);
        draw(0,color&0xff000000);
        return;
    }
    case 18: {
        auto tint=Tint386(color);
        int angle=data.m_08[2];
        float hw=rect.w*.5f, hh=rect.h*.5f;
        float rad=(angle/1000.f)*3.14159274f/-180.f;
        float c=angle ? cosf(rad) : 1, s=angle ? sinf(rad) : 0;
        Unk_HudVertex v[4];
        for (int i=0;i<4;i++) {
            bool right=i==1 || i==2, bottom=i>=2;
            float x=right ? hw : -hw, y=bottom ? hh : -hh;
            v[i].m_pos[0]=angle ? (x*c-y*s)+(rect.x+hw) : (right ? rect.x+rect.w : rect.x);
            v[i].m_pos[1]=angle ? (x*s+y*c)+(rect.y+hh) : (bottom ? rect.y+rect.h : rect.y);
            v[i].m_pos[2]=0;
            v[i].m_uv={float(right),float(!bottom)};
            v[i].m_color0.m=UnkR_Load(tint);
        }
        Unk_HudQuad q;
        sub_0af7f30(&q,v,v+1,v+2,v+3);
        sub_031c2b0(ctx,batch,8,&q);
        return;
    }
    case 20: {
        Unk_HudQuad q;
        Unk_Vec4f tint={{.5f,.5f,.5f,(color>>24)*(1.f/255.f)*.8f}};
        Box386(q,rect,tint);
        Unk_HudVec2 center={rect.x+.5f*rect.w,rect.y+.5f*rect.h};
        sub_0af8420(&q,&center,(int32_t)g_156a480->field_130/300.f*3.f);
        sub_031c2b0(ctx,batch,20,&q);
        return;
    }
    case 21: case 22: {
        auto tint=Tint386(color,kind==21 ? .75f : .25f);
        Unk_MenuSize origin(rect.x,rect.y);
        if (kind==21) sub_0334980(p,batch,ctx,&origin,&tint);
        else sub_0334ce0(p,batch,ctx,&origin,&tint);
        return;
    }
    case 23: {
        float alpha=(color>>24)*(1.f/255.f);
        Unk_HudQuad bg;
        Box386(bg,rect,{{0,0,0,alpha}});
        sub_031c2b0(ctx,batch,9,&bg);
        float dx=(rect.w-40)/16.f, height=(rect.h-40-18)/4.f;
        if (!sub_0af9ce0(&state,nullptr,nullptr,nullptr)) return;
        float start=rect.x+20, top=floorf(rect.y+20), step=floorf(height+6);
        for (int col=0;col<16;col++) {
            float x0=floorf(start+col*dx), x1=floorf(start+(col+1)*dx);
            float k=powf(powf((col+1)/16.f,2.2f)+0.f,1.f/2.2f);
            float y=top;
            for (int row=0;row<4;row++,y+=step) {
                Unk_Vec4f tint={{row==0 || row==3 ? k : 0,
                                 row==1 || row==3 ? k : 0,
                                 row==2 || row==3 ? k : 0,alpha}};
                Unk_HudVec2 a={x0,y}, b={x1,y+height}, uv0={0,0}, uv1={1,1};
                Unk_Vec4f white={{1,1,1,1}};
                Unk_HudQuad q;
                sub_0af8000(&q,&a,&b,&tint,&tint,&uv0,&uv1,&white);
                sub_0af9970(&state,&q,1.f);
            }
        }
        sub_0af9ab0(&state,false);
        return;
    }
    case 24: case 31: case 32: {
        auto tint=Tint386(color);
        auto alternate=tint;
        if (kind!=24) alternate.m[3]=data.m_08[2]/100.f;
        Unk_HudVertex v[4];
        for (int i=0;i<4;i++) {
            bool right=i==1 || i==2, bottom=i>=2;
            float x=right ? rect.x+rect.w : rect.x;
            float y=bottom ? rect.y+rect.h : rect.y;
            v[i].m_pos[0]=x;
            v[i].m_pos[1]=y;
            v[i].m_pos[2]=0;
            if (kind==24) v[i].m_uv={right ? .9f : .1f,bottom ? .9f : .1f};
            else v[i].m_uv={x/72.f,y/128.f};
            v[i].m_color0.m=UnkR_Load((kind==31 ? bottom : right) ? alternate : tint);
        }
        Unk_HudQuad q;
        sub_0af7f30(&q,v,v+1,v+2,v+3);
        if (kind==24) sub_0af9680(&state,sub_0af6920(sub_0af54e0(0xb39cc602,0)),&q,nullptr);
        else sub_031c2b0(ctx,batch,9,&q);
        return;
    }

    case 25: case 26: {
        auto tint = Tint386(color);
        Unk_MenuBorder shadow = {18, {}, {{0,0,0,tint.m[3]*.75f}}, 10,0,.001f,0};
        if (kind==25 && (data.m_08[2]&16))
            sub_031daa0(ctx,batch,&shadow,&rect,10.f);
        if (kind==26 || !(data.m_08[2]&64)) {
            Unk_Vec4f dark = {{tint.m[0]*.25f,tint.m[1]*.25f,tint.m[2]*.25f,tint.m[3]*.75f}};
            Unk_HudQuad base, pattern;
            Box386(base,rect,dark);
            sub_031c2b0(ctx,batch,9,&base);
            Box386(pattern,rect,tint,{rect.x/256.f,rect.y/256.f},
                   {(rect.x+rect.w)/256.f,(rect.y+rect.h)/256.f});
            sub_031c2b0(ctx,batch,17,&pattern);
        }
        if (kind==26) return;

        uint8_t alpha = color>>24;
        Unk_MenuBorder edge = {14, {}, {}, 10,0,7.f/4096.f,0};
        if (data.m_08[2]&8) {
            Unk_MenuRect side(8+rect.x,8+rect.y,34,rect.h-16);
            edge.m_color = Tint386(sub_0374930(0xb303576a,alpha),.75f);
            edge.m_u = (side.y*side.x)/128000.f;
            sub_031daa0(ctx,batch,&edge,&side,0);
            side = rect;
            side.x = rect.x+rect.w-50+8;
            side.y += 8;
            side.w = 34;
            side.h -= 16;
            // Both edges use the phase derived from the left side.
            sub_031daa0(ctx,batch,&edge,&side,0);
        }
        if (data.m_08[2]&32) {
            Unk_MenuBorder inset = shadow;
            inset.m_width = 12;
            inset.m_2c = 1;
            for (int i=0;i<4;i++) inset.m_color.m[i] = tint.m[i]*.5f;
            Unk_MenuRect inner(rect.x+5,rect.y+5,rect.w-10,rect.h-10);
            sub_031daa0(ctx,batch,&inset,&inner,0);
        }
        auto key = (data.m_08[2]&2) ? 0x69d545c1u :
                   (data.m_08[2]&4) ? 0xb303576au : 0x9d29eeeeu;
        edge.m_color = Tint386(sub_0374930(key,alpha));
        edge.m_u = (rect.x*rect.y)/128000.f;
        sub_031daa0(ctx,batch,&edge,&rect,0);
        return;
    }
    case 27: {
        auto tint = Tint386(color);
        sub_0334ef0(p,batch,ctx,&rect,&tint);
        return;
    }
    case 28: case 29: case 36: case 39: case 41: case 42: {
        Unk_Vec4f tint = Tint386(color);
        Unk_HudVec2 uv0={0,0}, uv1={1,1};
        void* texture = nullptr;
        void* icon = nullptr;
        const uint8_t* record = nullptr;
        int variant = kind;
        float trim = 0;
        if (kind==28) {
            rect.h=4;
            rect.y-=2;
            auto c=sub_0374850(0x89f48483,float(color>>24)/255.f);
            __builtin_memcpy(tint.m,c.m,sizeof(c.m));
            uv1.x=rect.w/512.f;
        } else if (kind==29) {
            uv0={1.f/64,1.f/64};
            uv1={63.f/64,63.f/64};
        } else if (kind==36) {
            record=static_cast<const uint8_t*>(sub_03eb400(data.m_08[2]));
            if (!record) return;
            texture=sub_0af6920(sub_0af6800(const_cast<uint8_t*>(record)+12));
            if (!texture) return;
            __builtin_memcpy(&uv0,record+0x2c,8);
            __builtin_memcpy(&uv1,record+0x34,8);
        } else {
            record=kind==39 ? reinterpret_cast<const uint8_t*>(sub_03ee650(g_15d5d40,data.m_08[2]))
                            : sub_03fb450(g_15d5d40,data.m_08[2]);
            if (!record) return;
            texture=sub_0af6920(sub_0af54e0(0xf518a1aa,0));
            if (!texture) return;
            const char* name;
            __builtin_memcpy(&name,record+0x10,8);
            icon=g_16e6300.sub_0994640(name);
            if (!icon) return;
            if (kind==39) {
                uv0.x=23.f/256;
                uv1.x=233.f/256;
            } else {
                variant=data.m_00;
                if (variant==42) trim=50;
            }
        }
        Unk_HudVertex corners[4];
        for (int i=0;i<4;i++) {
            bool right=i==1 || i==2, bottom=i>=2;
            auto& v=corners[i];
            v.m_pos[0]=right ? rect.x+rect.w : rect.x;
            v.m_pos[1]=bottom ? rect.y+rect.h-trim : rect.y;
            v.m_pos[2]=0;
            v.m_uv={right ? uv1.x : uv0.x,bottom ? uv1.y : uv0.y};
            v.m_color0.m=UnkR_Load(tint);
        }
        Unk_HudQuad q;
        sub_0af7f30(&q,corners,corners+1,corners+2,corners+3);
        if (kind==28 || kind==29) {
            sub_031c2b0(ctx,batch,kind==28 ? 14 : 15,&q);
            return;
        }
        auto rotate = [&](Unk_HudQuad& quad) {
            float angle;
            __builtin_memcpy(&angle,&data.m_20,4);
            if (angle!=0) {
                Unk_HudVec2 center={.5f*rect.w+rect.x,.5f*rect.h+rect.y};
                sub_0af8420(&quad,&center,angle);
            }
        };
        if (kind!=36) rotate(q);
        sub_0af9680(&state,texture,&q,icon);
        if (variant!=42) return;

        // A single icon for each distinct game type, ordered by type index.
        uint8_t seen[16]={};
        int count=0;
        for (int64_t i=0;;i++) {
            const uint8_t* list;
            __builtin_memcpy(&list,record+0x30,8);
            int32_t n;
            __builtin_memcpy(&n,list,4);
            if (i>=n) break;
            const uint8_t* keys;
            __builtin_memcpy(&keys,list+8,8);
            uint32_t key;
            __builtin_memcpy(&key,keys+i*8,4);
            int16_t index=sub_03fb8a0(g_15d5d40,key);
            if (index<0) continue;
            auto* entry=sub_03fb220(g_15d5d40,index);
            if (!entry) continue;
            int32_t type;
            __builtin_memcpy(&type,reinterpret_cast<const uint8_t*>(entry)+12,4);
            count+=seen[type]^1;
            seen[type]=1;
        }
        if (!count) return;
        float scale=rect.w/440.f;
        float size=scale*46, gap=scale*20, half=size*.5f;
        float start=rect.w*.5f+rect.x-(count*size+(count-1)*gap)*.5f;
        float y=rect.y+rect.h+scale*(-12.f)-half;
        tint.m[3]=powf(tint.m[3],4);
        int j=0;
        for (int i=0;i<16;i++) {
            if (!seen[i]) continue;
            auto* rules=sub_03fc230(g_15d5d40,i);
            float x=half+(j*(size+gap)+start);
            Unk_HudVec2 lo={x-half,y-half},hi={half+x,half+y};
            Unk_HudVec2 uvStart={0,0},uvEnd={1,1};
            Unk_Vec4f white={{1,1,1,1}};
            Unk_HudQuad marker;
            sub_0af8000(&marker,&lo,&hi,&tint,&tint,&uvStart,&uvEnd,&white);
            rotate(marker);
            uint32_t id;
            __builtin_memcpy(&id,reinterpret_cast<const uint8_t*>(rules)+8,4);
            sub_0af9630(&state,sub_0af54e0(id,1),&marker);
            ++j;
        }
        return;
    }
    case 30: {
        Unk_HudQuad q;
        Box386(q,rect,Tint386(color));
        sub_031c2b0(ctx,batch,9,&q);
        return;
    }
    case 33: {
        Unk_MenuBorder border={14,{},Tint386(color),2,0,1,0};
        sub_031daa0(ctx,batch,&border,&rect,0);
        return;
    }
    case 34: {
        if (data.m_08[2]<=0) return;
        float scale=rect.w/40.f;
        float inset=__builtin_ceilf(scale*4), width=__builtin_ceilf(scale*5);
        auto tint=Tint386(color,.4f);
        for (int i=0;i<6 && i<data.m_08[2];i++) {
            float h=rect.h-(inset+inset)-(5-i);
            float x=i*(width+1)+(inset+rect.x);
            float y=rect.h+rect.y-inset-h;
            Unk_HudQuad q;
            Box386(q,{x,y,width,h},tint);
            sub_031c2b0(ctx,batch,9,&q);
        }
        return;
    }
    case 37: {
        auto c=sub_0374850(data.m_08[2] ? 0x17821399 : 0x3ca691f3,1);
        auto tex=sub_0af6920(sub_0af54e0(data.m_08[2]==2 ? 0x6f8a76d6 : 0xff48ddb5,1));
        if (!tex) return;
        auto tint=Tint386(color);
        for (int i=0;i<4;i++) tint.m[i]*=c.m[i];
        Unk_HudQuad q;
        Quad386(q,rect,tint);
        sub_0af9680(&state,tex,&q,nullptr);
        return;
    }
    case 38: {
        auto tex=sub_0af6920(sub_0af54e0(data.m_08[2]>3 ? 0x75eba004 : 0x23e5ea6f,1));
        int row=data.m_08[2]&3;
        Unk_HudQuad q;
        Box386(q,rect,Tint386(color),{0,row*.25f},{1,(row+1)*.25f});
        sub_0af9680(&state,tex,&q,nullptr);
        return;
    }

    case 8: case 19: {
        auto ref=sub_0af54e0(0x142839c4,0);
        auto tint=Tint386(color);
        bool flip=data.m_08[2]==-1;
        sub_0af6c00(batch,ref,&tint,false,true,{rect.x,rect.y},{rect.w,rect.h},
                    {0,1},{flip?0.f:1.f,1},{flip?1.f:0.f,0});
        return;
    }
    case 49: {
        static const uint32_t ids[]={0x11a3fc8e,0x16551f88,0x1e4e3a82};
        unsigned index=data.m_08[2];
        auto tint=Tint386(color,p->fade);
        auto layer=[&](void* texture){
            if (!texture) return;
            Unk_HudQuad q;
            Quad386(q,rect,tint);
            sub_0af9680(&state,texture,&q,nullptr);
        };
        layer(sub_0af6920(sub_0af54e0(index<3?ids[index]:0,1)));
        layer(p->texture);
        return;
    }
    case 50: {
        Unk_MenuColorXform style;
        style.m[4]=p->fade;
        Unk_MenuColorXform copy(style);
        auto pulse=sub_039ef00(&copy,rect.y/15.f,1.1f);
        auto c=sub_031aab0(&pulse);
        Unk_Vec4f tint={{c.m[0],c.m[1],c.m[2],p->fade*c.m[3]}};
        auto icon=g_16e6300.sub_0994640("indicators/newitem");
        if (!icon) return;
        auto tex=sub_0af6920(sub_0af54e0(0xf518a1aa,0));
        if (!tex) return;
        float dx=rect.w*(pulse.m[0]-1),dy=rect.h*(pulse.m[0]-1);
        Unk_HudQuad q;
        Quad386(q,{rect.x-dx,rect.y-dy,rect.w+(dx+dx),rect.h+(dy+dy)},tint);
        sub_0af9680(&state,tex,&q,icon);
        return;
    }
    case 53: {
        sub_0810ac0();
        if (data.m_08[2]) return;
        Unk_HudVec2 center={rect.x+.5f*rect.w,rect.y+.5f*rect.h};
        float dx=.15f*rect.w,dy=.65f*rect.h;
        Unk_HudQuad q;
        Quad386(q,{(rect.x-dx)-100.f,rect.y-dy,rect.w+(dx+dx),rect.h+(dy+dy)},Tint386(color));
        float angle;
        __builtin_memcpy(&angle,&data.m_20,4);
        sub_0af8420(&q,&center,angle);
        sub_031c2b0(ctx,batch,7,&q);
        return;
    }
    default: {
        if (data.m_00-55u>2001u) return;
        bool second=kind>=1056;
        int cell=kind-(second?1056:55);
        int mode=(sub_0810ac0().m_value==g_1647ac4.m_value?24:4)+int(second);
        float u0=(cell/16)*.25f,v0=(cell%16)*.0625f;
        float u1=u0+.25f,v1=v0+.0625f;
        if (!second) {
            u0+=1.f/128; u1-=1.f/128;
            v0+=1.f/512; v1-=1.f/512;
        }
        Unk_HudVec2 center={rect.x+.5f*rect.w,rect.y+.5f*rect.h};
        Unk_HudVertex corners[4];
        auto tint=Tint386(color);
        for (int i=0;i<4;i++) {
            bool right=i==1 || i==2,bottom=i>=2;
            auto& v=corners[i];
            v.m_pos[0]=right?rect.x+rect.w:rect.x;
            v.m_pos[1]=bottom?rect.y+rect.h:rect.y;
            v.m_pos[2]=0;
            v.m_uv={right?u1:u0,bottom?v1:v0};
            v.m_14[0]=float(right);
            v.m_14[1]=float(bottom);
            v.m_color0.m=UnkR_Load(tint);
        }
        Unk_HudQuad q;
        sub_0af7f30(&q,corners,corners+1,corners+2,corners+3);
        float angle;
        __builtin_memcpy(&angle,&data.m_20,4);
        sub_0af8420(&q,&center,angle);
        sub_031c2b0(ctx,batch,mode,&q);
        return;
    }

    case 43: {
        float value=(float)data.m_08[2];
        auto texture=sub_0af6920(sub_0af54e0(0xf33becb4,1));
        if (!sub_0af9ce0(&state,texture,nullptr,nullptr)) return;
        Unk_HudQuad q;
        auto tint=Tint386(color);
        for (auto& vertex:q.m_verts) vertex.m_color0.m=UnkR_Load(tint);
        float fraction=value/1000.f;
        if (fraction>1) fraction=1;
        float arc=(fraction+fraction)*3.14159274f;
        int count=(int)(arc/.209439516f+1.f);
        float outer=rect.w*.5f, inner=rect.w*.25f;
        float cx=rect.x+rect.w*.5f,cy=rect.y+rect.h*.5f;
        for (int i=0;i<count;i++) {
            auto edge=[&](int index,int inside,int outside){
                float angle=(arc*index)/(float)count+1.57079637f;
                float c=_FSin(angle,1),s=_FSin(angle,0);
                auto point=[&](int k,float radius,float uv){
                    auto& v=q.m_verts[k];
                    v.m_pos[0]=cx+radius*c;
                    v.m_pos[1]=cy+radius*s;
                    v.m_pos[2]=0;
                    v.m_uv={.5f+uv*c,.5f+uv*s};
                };
                point(inside,inner,inner*.45f/outer);
                point(outside,outer,.45f);
            };
            edge(i,0,1);
            edge(i+1,3,2);
            if (arc<6.28218555f && i==count-1) {
                for (int k=2;k<4;k++)
                    q.m_verts[k].m_color0.m=_mm_blend_ps(q.m_verts[k].m_color0.m,_mm_setzero_ps(),8);
            }
            sub_0af9970(&state,&q,1.f);
        }
        sub_0af9ab0(&state,false);
        return;
    }
    case 44: {
        uint32_t value=data.m_08[2];
        char buffer[32];
        void* texture=sub_0af6920(sub_0af54e0(0xf518a1aa,0));
        if (texture) {
            sprintf(buffer,"ranks/%i",(int)(value/1000));
            auto icon=g_16e6300.sub_0994640(buffer);
            if (icon) {
                Unk_HudQuad q;
                Box386(q,{rect.w-rect.h+rect.x,rect.y,rect.h,rect.h},Tint386(color));
                sub_0af9680(&state,texture,&q,icon);
            }
        }
        rect.w-=rect.h;
        sprintf(buffer,"%d",(int)(value%1000));
        auto packed=sub_0ba13c0(color);
        Unk_HudTextParams t;
        t.m_28=0;
        for (int i=0;i<4;i++) {
            unsigned channel=(packed>>(8*i))&255;
            t.m_28=(t.m_28<<8)|(channel<240?channel:240);
        }
        t.m_34=0x52;
        float scale=rect.h/60.f;
        t.m_00[0]=rect.x+scale*0.f;
        t.m_00[1]=rect.y+scale*4.f;
        t.m_94[0]=rect.w;
        t.m_94[1]=rect.h;
        t.m_30=1;
        t.m_20[0]=t.m_20[1]=scale;
        t.m_2c=amount;
        __builtin_memcpy(t.m_rows,(const char*)ctx+0x20,64);
        if (p->clip.w!=0) {
            t.m_08[2]=p->clip.x;
            t.m_08[3]=p->clip.x+p->clip.w;
            t.m_18=p->clip.y;
            t.m_1c=p->clip.y+p->clip.h;
        }
        sub_0baed20(batch,&t,buffer);
        return;
    }
    case 45: {
        auto tint=Tint386(color);
        sub_0374850(0xb303576a,tint.m[3]);
        auto* win=static_cast<Unk_WindowContext*>(batch);
        sub_031c120(ctx,win,&rect,color);
        Unk_MenuRect inset(rect.x+1,rect.y+1,rect.w-2,rect.h-2);
        sub_031c120(ctx,win,&inset,color&0xff000000);
        if (!data.m_08[2]) return;
        float width=((float)data.m_08[2]*(rect.w-4))/10000.f;
        if (width<1) width=1;
        Unk_HudQuad q;
        Quad386(q,{rect.x+2,rect.y+2,width,rect.h-4},tint);
        q.m_verts[0].m_color0.m=q.m_verts[3].m_color0.m=_mm_setr_ps(0,0,0,tint.m[3]);
        sub_031c2b0(ctx,batch,9,&q);
        return;
    }
    case 46: {
        Unk_HudQuad q;
        Box386(q,rect,Tint386(color));
        sub_031c2b0(ctx,batch,22,&q);
        return;
    }
    case 47: case 48: {
        uint32_t flags=data.m_08[2];
        uint32_t key=kind==48?0x9f207901:((flags&0x10000000)?0x47b111ff:0xee4520fd);
        auto tex=sub_0af6920(sub_0af54e0(key,0));
        if (!tex) return;
        sub_032c5e0(tex);
        Unk_HudVertex corners[4];
        Unk_HudVec2 uv[]={{0,0},{1,0},{1,1},{0,1}};
        auto tint=Tint386(color);
        for (int i=0;i<4;i++) {
            bool right=i==1 || i==2,bottom=i>=2;
            auto& v=corners[i];
            v.m_pos[0]=right?rect.x+rect.w:rect.x;
            v.m_pos[1]=bottom?rect.y+rect.h:rect.y;
            v.m_pos[2]=0;
            if (kind==47) {
                v.m_uv={rect.x/1280.f+(right?rect.w/1280.f:0),
                        rect.y/720.f+(bottom?rect.h/720.f:0)};
            } else v.m_uv=uv[((flags>>24)+i)&3];
            v.m_14[0]=0;
            v.m_14[1]=1;
            v.m_color0.m=UnkR_Load(tint);
        }
        Unk_HudQuad q;
        sub_0af7f30(&q,corners,corners+1,corners+2,corners+3);
        sub_0af9680(&state,tex,&q,nullptr);
        return;
    }
    case 51:
        sub_039a0d0(g_159b218,batch,data.m_08[2],&rect,Tint386(color).m[3]);
        return;
    case 52: {
        Unk_HudTexRef ref;
        __builtin_memcpy(&ref.m_table,&data.m_08[3],8);
        ref.m_index=data.m_1c;
        if (!sub_0af9ce0(&state,sub_0af6920(ref),nullptr,nullptr)) return;
        Unk_HudSliceRect slice={{rect.w,rect.h,rect.x,rect.y,{0,0},{1,1}},
                                {14.5f,14.3f},{.0625f,.25f},{{1,1,1,1}}};
        auto tint=Tint386(color);
        Unk_HudVec2 offset={0,0};
        sub_0afa380(&state,&slice,&offset,&tint);
        sub_0af9ab0(&state,false);
        return;
    }

    case 54: {
        auto handle=sub_0af54e0(0xc9278fb3,0);
        rect.x+=int(rect.w-rect.h);
        rect.w=rect.h;
        Unk_HudQuad q;
        Box386(q,rect,Tint386(color|0xffffff));
        // Rechecks the live type after building the quad, as in cases 14 and 15.
        if (data.m_00==14) {
            Unk_HudVec2 center={rect.x+.5f*rect.h,rect.y+.5f*rect.h};
            sub_0af8420(&q,&center,3.14159274f);
        }
        sub_0af9680(&state,sub_0af6920(handle),&q,nullptr);
        return;
    }

    }
}
