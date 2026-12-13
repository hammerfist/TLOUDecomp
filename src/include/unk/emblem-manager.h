// TU396. The menu and player emblems each have four eight-byte layers.
// Offset and stride evidence from 0x37e680, 0x37e6d0 and 0x37f640.
#pragma once
#include "unk/game-net.h"
#include "unk/startup.h"
#include "unk/render.h"
#include "unk/state-script.h"
#include "unk/assert.h"
#include "unk/sce-net.h"
#include "unk/corelib-memory.h"
#include <stdio.h>
#include <string.h>

extern Unk_ScriptPointer g_15988d0[4],g_1598930,g_1598950[4];
extern U32 g_1598710;
extern float g_1598720[4];
extern Unk_179f820 g_179f820;
void* sub_00fad40(Unk_ScriptPointer*);
U8* sub_09b1f00();
void sub_03882f0(Unk_NetPlayerTracker*,I32,U64);
void sub_03a7070(void*,const void*);
void* sub_03a6fe0(void*);
void sub_03a5e30(void*);
bool sub_0bebb00(const void*,U32);
class NdGameObject;
void sub_07e9f30(NdGameObject*,int,U32,U64);
void sub_0b32ad0(Unk_GfxContext*,const char*);
void sub_0b32ae0(Unk_GfxContext*);
void ClearRenderSurface(Unk_GfxContext*,void*,const void*,U32,U32);
void sub_0b309c0(Unk_GfxContext*,void*,U32,U32);

namespace Unk_Emblem {
struct Layer {
    U8 image,angle,scale,pad03,color,opacity,field06,pad07;
};
struct Design {
    I32 count;
    Layer layers[4];
};
struct Color { float v[4]; };
struct Shape { U32 id,pad; const char* name; U64 field10; };
struct Job {
    Design design;
    I32 player;
    Color colors[4];
    float scale[4];
    char names[4][256];
    I32 indices[4];
};
static_assert(sizeof(Job)==0x488,"emblem job");
template<class T> inline T& at(const void* p,I64 offset)
{
    return *(T*)((U8*)p+offset);
}
inline Design& design(void* p) { return at<Design>(p,4); }
inline Layer& selected(void* p) { return design(p).layers[at<U32>(p,0x198)]; }
inline Layer& active(void* p,I32 layer)
{
    return at<Design>(p,at<I32>(p,0x50)<0 ? 4 : 0x28).layers[layer];
}
inline U8* profile(I32 screen)
{
    return (U8*)g_15c1f80+screen*0xf170LL;
}
inline Unk_TextureMap* texture(void* p,int index)
{
    return (Unk_TextureMap*)((U8*)p+0x58+index*32);
}
inline const Unk_DcList<Shape>* shapes(I32 layer)
{
    return (const Unk_DcList<Shape>*)sub_00fad40(g_15988d0+layer);
}
inline const Unk_DcList<Color>* palette()
{
    return (const Unk_DcList<Color>*)sub_00fad40(&g_1598930);
}
inline const Color& color(I32 n)
{
    I32 index=n%palette()->m_count;
    return palette()->m_items[index];
}
inline Unk_NetPlayerTracker* tracker(U32 i) { return sub_03ec900(g_15d5d40,i); }
}
