// Multiplayer emblem management, editing, texture binding and draw submission.
#include "unk/emblem-manager.h"
using namespace Unk_Emblem;

// @func 0x0037e4f0
void sub_037e4f0(void* dest,const void* source)
{
    auto& d=*(Design*)dest;
    d.count=0;
    for (auto& layer:d.layers) layer.image=0;
    for (int i=0;i<4;i++) d.layers[d.count++]=((const Layer*)source)[i];
}

// @func 0x0037e540
void sub_037e540(void* p)
{
    at<U8>(p,0)=1;
    for (U32 i=0;i<8;i++) {
        auto t=tracker(i);
        if (t) memset((U8*)t+0x6b0,0,16);
    }
}

// Both retail tracker hooks have a single ret.
// @func 0x0037e660
void sub_037e660(void*,Unk_NetPlayerTracker*) {}

// @func 0x0037e670
void sub_037e670(void*,I32,Unk_NetPlayerTracker*) {}

// @func 0x0037e6d0
void sub_037e6d0(void* p,I32 player)
{
    U8* frame=sub_09b1f00();
    Unk_AllocContext context={0x31};
    Job* job=(Job*)sub_0c81190(sizeof(Job),&context);
    for (auto& c:job->colors) c={{0,0,0,1}};
    at<Job*>(frame,0xb8)=job;
    job->design=at<Design>(p,player==-1?4:0x28);
    job->player=player;
    for (int i=0;i<4;i++) {
        auto& layer=job->design.layers[i];
        I32 image=layer.image%shapes(i)->m_count;
        job->indices[i]=image;
        job->colors[i]=color(layer.color);
        sprintf(job->names[i],"emblems/%s",shapes(i)->m_items[image].name);
        float lo=at<float>(sub_00fad40(g_1598950+i),0);
        float hi=at<float>(sub_00fad40(g_1598950+i),4);
        job->scale[i]=lo+(hi-lo)*(layer.scale/255.0f);
    }
}

// @func 0x0037e680
void sub_037e680(void* p,I32 player)
{
    at<I32>(p,0x50)=player;
    auto t=tracker(player&7);
    Design& d=at<Design>(p,0x28);
    d.count=4;
    memcpy(d.layers,(U8*)t+0xa98,32);
    sub_037e6d0(p,player);
}

static Unk_TextureMap* icon(const char* name)
{
    char path[128];
    sprintf(path,"emblems/%s",name);
    return g_16e6300.sub_0994640(path);
}

static Unk_TextureMap* layerIcon(I32 i,U8 image)
{
    I32 index=image%shapes(i)->m_count;
    return icon(shapes(i)->m_items[index].name);
}

// @func 0x0037e8d0
void sub_037e8d0(void*)
{
    for (int i=0;i<8;i++) {
        auto t=tracker(i);
        if (t->vf_20(false)) {
            U8 images[4];
            for (int j=0;j<4;j++) images[j]=at<U8>(t,0xa98+8*j);
            for (int j=0;j<4;j++) layerIcon(j,images[j]);
        }
    }
    g_16e6300.sub_0994640("emblems/spray-01");
    g_16e6300.sub_0994640("emblems/emblem-16-drips");
}

// @func 0x0037eb10
void sub_037eb10(void* p)
{
    I32& player=at<I32>(p,0x50);
    if (player!=-1) {
        for (int j=0;j<2;j++) sub_03882f0(tracker(player),j,(U64)texture(p,2+player));
        player=-1;
    } else if (at<U8>(&g_16e6300,0x8b88)) {
        auto fallback=texture(p,1);
        for (int i=0;i<8;i++) {
            auto t=tracker(i);
            if (t->vf_20(false) && (at<void*>(t,0x6b0)==fallback || at<void*>(t,0x6b8)==fallback)) {
                sub_037e680(p,i);
                return;
            }
        }
    }
}

// @func 0x0037fb70
void sub_037fb70(void* p)
{
    design(p).count=0;
    for (auto& layer:design(p).layers) layer.image=0;
}

// @func 0x0037ee00
void sub_037ee00(void* p)
{
    // Q14: both designs (+0x04, +0x28) cleared inline, images before the count: the original's
    // store order here, the reverse of the out-of-line sub_037fb70.
    for (int i=0;i<2;i++) {
        Design& d=at<Design>(p,4+0x24*i);
        for (auto& layer:d.layers) layer.image=0;
        d.count=0;
    }
    for (int i=0;i<10;i++) {
        memset(texture(p,i),0,16);
        at<U8>(texture(p,i),16)=0;
    }
    at<I32>(p,0x198) = 0;
    at<I32>(p,0x19c) = 0;
    at<U8>(p,0)=1;
}

// @func 0x0037eee0
void sub_037eee0(void* p)
{
    at<void*>(p,0x78)=g_1a39230;
    at<U8>(p,0x88)=1;
}

static Unk_ScriptPointer resolve(U32 id)
{
    Unk_ScriptPointer ref={nullptr,-1,id,nullptr};
    sub_002e8f0(&ref);
    return ref;
}

// @func 0x0037f170
void sub_037f170()
{
    g_15988d0[0]=resolve(0xc7f8567c);
    g_15988d0[1]=resolve(0xe2311588);
    g_15988d0[2]=g_15988d0[3]=resolve(0x03ffae77);
    g_1598950[0]=resolve(0x88f9bd5c);
    g_1598950[1]=resolve(0x83d670b8);
    g_1598950[2]=g_1598950[3]=resolve(0x4cfe4557);
    g_1598930=resolve(0xbcbbdfbd);
}

static void createTextures(void* p)
{
    for (int i=0;i<8;i++) texture(p,2+i)->CreateFromPreset(0x61+i);
    texture(p,0)->CreateFromPreset(0x60);
}

// @func 0x0037ef00
void sub_037ef00(void* p)
{
    createTextures(p);
    if (at<U8>(p,0)) {
        at<U8>(p,0)=0;
        for (int i=0;i<8;i++) {
            auto t=tracker(i);
            for (int j=0;j<2;j++) sub_03882f0(t,j,(U64)texture(p,1));
        }
    }
    at<I32>(p,0x50)=-1;
    at<I32>(p,0x4c)=at<I32>(g_158d680,0x2890);
    sub_037f170();
}

// The retail function consists solely of ret.
// @func 0x0037f160
void sub_037f160(void*) {}

// @func 0x0037f3c0
Unk_TextureMap* sub_037f3c0(void* d,I32 layer)
{
    return layerIcon(layer,((Design*)d)->layers[layer].image);
}

// @func 0x0037f450
Unk_TextureMap* sub_037f450(void* p,I32 layer)
{
    return layerIcon(layer,active(p,layer).image);
}

// @func 0x0037f4f0
U32 sub_037f4f0(void* p,I32 layer)
{
    const auto& c=color(active(p,layer).color);
    U32 packed=0;
    for (int i=0;i<4;i++) {
        float v=c.v[i];
        v=v>0 ? v : 0;
        packed|=(U32)((v<1?v:1)*255.0f)<<(i*8);
    }
    return packed;
}

// @func 0x0037f5d0
Unk_TextureMap* sub_037f5d0(void*,I32 layer,I32 index)
{
    return icon(shapes(layer)->m_items[index].name);
}

static void drawLayer(Unk_HudQuadState& state,const Job& job,int i)
{
    void* base=sub_0af6920(sub_0af54e0(0x4edc816b,0));
    auto map=g_16e6300.sub_0994640(job.names[i]);
    if (!job.indices[i] || !map) return;
    Unk_HudTextures textures;
    sub_0af8800(&textures,base,map,map,nullptr);
    auto& layer=job.design.layers[i];
    auto& c=job.colors[i];
    float angle=layer.angle/255.0f;
    float half=job.scale[i]*0.5f;
    Unk_HudVec2 center={0.5f,0.5f};
    Unk_HudQuad quad;
    quad.m_100=0x3f800000;
    for (int j=0;j<4;j++) {
        auto& v=quad.m_verts[j];
        bool right=j==1 || j==2;
        bool top=j>=2;
        v.m_pos[0]=right ? 0.5f+half : 0.5f-half;
        v.m_pos[1]=top ? 0.5f-half : 0.5f+half;
        v.m_pos[2]=0;
        v.m_uv.x=v.m_14[0]=right?1.0f:0.0f;
        v.m_uv.y=v.m_14[1]=top?1.0f:0.0f;
        v.m_color0.m=_mm_setr_ps(c.v[0],c.v[1],c.v[2],layer.opacity/255.0f);
    }
    sub_0af8420(&quad,&center,(angle+angle)*3.14159265f);
    for (auto& v:quad.m_verts) {
        v.m_pos[0]*=1280;
        v.m_pos[1]*=720;
        v.m_pos[2]*=0;
    }
    if (sub_0af9830(&state,&textures,nullptr)) {
        sub_0af9970(&state,&quad,1.0f);
        sub_0af9ab0(&state,true);
    }
}

// @func 0x0037f640
void RenderEmblem(Unk_GfxContext* ctx,void* data)
{
    Unk_WindowContext window(3,ctx);
    auto& job=*(Job*)data;
    if (job.player<-1 || job.player>7) {
        RECON_ASSERT(false,"false","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/emblem-manager.cpp","RenderEmblem",0x121);
        return;
    }
    sub_0b32ad0(window.m_08,"RenderEmblem");
    U32 set=job.player+0x6f;
    sub_0abd6e0(g_17a1290,ctx,set,0,0,false);
    U8* targets=g_17a1290+0x4850+0x50*set;
    for (U32 i=0;i<at<U32>(targets,0);i++) {
        auto target=at<void*>(targets,8+8*i);
        ClearRenderSurface(ctx,at<void*>(target,0x20),g_1598720,0,i);
    }
    alignas(16) U8 layout[128];
    memcpy(layout,&g_179f820,0x6e);
    memcpy(layout+0x70,(U8*)&g_179f820+0x70,16);
    at<U32>(layout,0x34)=1280;
    at<U32>(layout,0xc)=720;
    at<U64>(layout,0x10)=0x3f800000;
    Unk_HudQuadState state;
    state.m_batch=&window;
    at<void*>(&state,8)=layout;
    sub_0af8800(&state.m_textures,nullptr,nullptr,nullptr,nullptr);
    for (int i=0;i<4;i++) drawLayer(state,job,i);
    sub_0b32ae0(window.m_08);
    for (U32 i=0;i<at<U32>(targets,0);i++) {
        auto target=at<void*>(targets,8+8*i);
        if (target) sub_0b309c0(ctx,at<void*>(target,0x20),i,0);
    }
}

// @func 0x0037fb60
void* sub_037fb60(void*,void* data) { return (U8*)data+4; }

// @func 0x0037fb90
void sub_037fb90(void* p,I32 screen)
{
    sub_037fb70(p);
    auto layers=design(p).layers;
    for (int i=0;i<4;i++) {
        auto& layer=layers[i];
        layer.image = 0;
        layer.angle = 0;
        layer.scale=layer.opacity=layer.field06=255;
        layer.color=(palette()->m_count*(i+1))/4-1;
    }
    layers[2].image=12;
    layers[2].color=13;
    sub_03a7070(profile(screen),layers);
}

static void loadDesign(void* p,I32 screen)
{
    at<I32>(p,0x4c)=screen;
    design(p).count=4;
    memcpy(design(p).layers,sub_03a6fe0(profile(screen)),32);
}

// @func 0x0037fcb0
void sub_037fcb0(void* p)
{
    createTextures(p);
    if (!at<U8>(p,0)) return;
    I32 previous=at<I32>(p,0x19c);
    at<I32>(p,0x19c)=4;
    if (previous>0) return;
    at<I32>(p,0x50)=-1;
    loadDesign(p,at<I32>(g_158d680,0x2890));
    sub_037e6d0(p,-1);
    sub_037f170();
}

// @func 0x0037fdd0
void sub_037fdd0(void*) { sub_037f170(); }

// @func 0x0037fde0
void sub_037fde0(void* p)
{
    sub_03a7070(profile(at<I32>(p,0x4c)),design(p).layers);
    sub_03a5e30(profile(at<I32>(p,0x4c)));
}

// @func 0x0037fe20
void sub_037fe20(void* p)
{
    if (!at<U8>(p,0)) {
        sub_037eb10(p);
        return;
    }
    if (at<I32>(p,0x4c)!=at<I32>(g_158d680,0x2890)) {
        sub_03a7070(profile(at<I32>(p,0x4c)),design(p).layers);
        loadDesign(p,at<I32>(g_158d680,0x2890));
        sub_037fcb0(p);
    }
    sub_037e6d0(p,-1);
}

// xor eax,eax and ret.
// @func 0x0037fec0
I32 sub_037fec0() { return 0; }

// @func 0x0037fed0
I32 sub_037fed0(void* p) { return at<I32>(p,0x50)==-1 ? 256 : 128; }

// @func 0x0037fef0
I32 sub_037fef0(void*,I32 layer) { return shapes(layer)->m_count; }

// @func 0x0037ff10
I32 sub_037ff10(void*) { return palette()->m_count; }

// @func 0x0037ff30
// Q14: Zero-extend the shape index to match the unsigned offset.
U32 sub_037ff30(void*,I32 layer,I32 index) { return shapes(layer)->m_items[static_cast<U32>(index)].id; }

static U32 byteChannel(float f) { return (U8)(I64)(255.0f*f); }

// @func 0x0037ff70
U32 sub_037ff70(void* p)
{
    const auto& c=color(selected(p).color);
    // Q14: channels ORed high to low, then the alpha: the original's conversion and or order.
    return byteChannel(c.v[2])<<16 | byteChannel(c.v[1])<<8 | byteChannel(c.v[0]) | 0xff000000;
}

// @func 0x0037fff0
U32 sub_037fff0(void*,U8 index)
{
    const auto& c=color(index);
    // Q14: channels ORed high to low, then the alpha: the original's conversion and or order.
    return byteChannel(c.v[0])<<16 | byteChannel(c.v[1])<<8 | byteChannel(c.v[2]) | 0xff000000;
}

// @func 0x00380070
void sub_0380070(void* p,U32 value) { selected(p).color=value; }

// Retail uses byte wrap detection rather than clamping the full delta.
static void adjust(U8& value,float delta,float factor)
{
    U8 old=value;
    value+=(I64)(delta*factor);
    if (delta<0 && value>old) value=0;
    if (delta>0 && value<old) value=255;
}

// @func 0x00380080
void sub_0380080(void* p,float rotation,float scale)
{
    selected(p).angle+=(I64)(rotation*2.5f);
    adjust(selected(p).scale,scale,5.0f);
}

// @func 0x003800e0
void sub_03800e0(void* p,float amount) { adjust(selected(p).field06,amount,2.5f); }

// @func 0x00380130
void sub_0380130(void* p,float amount) { adjust(selected(p).opacity,amount,2.5f); }

// @func 0x00380180
float sub_0380180(void* p) { return selected(p).scale/255.0f; }

// @func 0x003801a0
float sub_03801a0(void* p)
{
    float angle=selected(p).angle/255.0f;
    return ((angle+angle)*3.14159265f+2.35619449f)*57.29578f;
}

// @func 0x003801e0
Unk_TextureMap* sub_03801e0(void*,U32 id)
{
    for (int layer=0;layer<3;layer++) {
        auto list=(const Unk_DcList<Shape>*)Unk_ScriptPointerGet(g_15988d0+layer);
        for (U32 i=0;i<(U32)list->m_count;i++)
            if (list->m_items[i].id==id) return icon(list->m_items[i].name);
    }
    return nullptr;
}

// @func 0x00380350
void sub_0380350(void* p,Process* player,Process* alternate)
{
    // The I32 declaration in game-net.h disagrees with the fallback tracker lookup.
    // 0x6ae3e0 passes a validated process in rdx. PlayerBase::vf_500 passes null.
    Unk_TextureMap* maps[3]={nullptr,nullptr,texture(p,1)};
    auto record=at<const void*>(player,0x38);
    if (at<I32>(g_15d5d40,0x57a8)==3) {
        auto t=sub_03f4800(g_15d5d40,player);
        if (!t) t=sub_03f4800(g_15d5d40,alternate);
        if (!t) maps[0]=maps[1]=maps[2];
        else if (sub_0bebb00(record,0x32f2d823) ||
                 at<U8>(t,0x658)==(sub_0bebb00(record,0xb6fad87b)?3:2))
            memcpy(maps,(U8*)t+0x6b0,16);
    } else if (sub_0bebb00(record,0x32f2d823)) {
        maps[0]=maps[1]=texture(p,0);
    } else {
        I32 kind=sub_0bebb00(record,0xb6fad87b)?3:2;
        if (at<I32>(sub_03a6f50(g_15c1f80),0x1e40)==kind) maps[0]=texture(p,0);
    }
    for (I32 i=0;i<at<I32(*)(Process*)>(at<void*>(player,0),0x4f0)(player);i++) {
        auto map=maps[i] ? maps[i] : maps[2];
        sub_07e9f30((NdGameObject*)player,i,1,map->m_valid ? (U64)map->m_pTexture : 0);
    }
}

// @func 0x00380520
void sub_0380520(void* p,I32 screen)
{
    sub_037f170();
    Design d;
    sub_037e4f0(&d,sub_03a6fe0(profile(screen)));
    bool changed=false;
    for (int i=0;i<4;i++) {
        U32 id=shapes(i)->m_items[design(p).layers[i].image].id;
        if (id && !sub_0406250(g_15dd3b0,0,id,0)) {
            d.layers[i].image=0;
            changed=true;
        }
    }
    if (changed) sub_03a7070(profile(at<I32>(p,0x4c)),&d);
}

// @func 0x003806d0
void sub_03806d0()
{
    g_1598710=0;
    Unk_ScriptPointer empty={nullptr,-1,0,nullptr};
    for (auto& shape:g_15988d0) shape=empty;
    sub_037ee00(g_1598730);
    g_1598930=empty;
    for (auto& range:g_1598950) range=empty;
}
