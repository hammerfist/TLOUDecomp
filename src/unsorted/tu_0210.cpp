// TU 210, 0x01aba20..0x01ac0c1, 6 functions. No source path string.
// game/ai/component inferred by neighbour-interpolation. Owner pending2. Offsets and virtual signatures inferred.
#include "unk/ai-anim-controllers.h"
using namespace Unk_Ctrl;

// Cache of visited polygons grouped by mesh name (five records, 256 bits each).
struct Unk_PolyHistory {
    struct Entry {
        I32 tick;
        U32 mesh;
        U64 visited[4];
    } entries[5];
    Entry* find(U32 mesh) {
        for (auto& entry:entries) if (entry.mesh==mesh) return &entry;
        return nullptr;
    }
};
static Unk_NavMesh* meshOf(const Unk_NavPoly* poly)
{
    Unk_NavMeshHandle handle={poly->m_meshId};
    return sub_08990d0(&handle);
}
Unk_NavPoly* sub_01abfb0(Unk_PolyHistory*,NavPolyHandle*,U32);


// @func 0x001aba20
void sub_01aba20(Unk_PolyHistory* self)
{
    for (auto& entry:self->entries) entry.mesh=0;
}

// @func 0x001aba50
void sub_01aba50(Unk_PolyHistory* self,const Unk_NavPoly* poly)
{
    if (!poly) return;
    U32 id=meshOf(poly)->m_nameId;
    I32 tick=at<I32>(g_156a480,0xa0);
    auto entry=self->find(id);
    if (!entry) {
        I32 oldest=tick;
        // The image seeds the replacement index with -1, assuming an older record.
        I32 index=-1;
        for (int i=0;i<5;i++) {
            if (self->entries[i].tick<oldest) {
                oldest=self->entries[i].tick;
                index=i;
            }
        }
        entry=self->entries+index;
        entry->mesh=id;
        for (auto& word:entry->visited) word=0;
    }
    entry->tick=tick;
    entry->visited[poly->m_iPoly>>6]|=U64(1)<<(poly->m_iPoly&63);
}

// @func 0x001abba0
bool sub_01abba0(Unk_PolyHistory* self,const Unk_NavPoly* poly)
{
    if (!poly) return false;
    auto entry=self->find(meshOf(poly)->m_nameId);
    return entry && ((entry->visited[poly->m_iPoly>>6]>>(poly->m_iPoly&63))&1);
}

// @func 0x001abc40
Unk_NavPoly* sub_01abc40(Unk_PolyHistory* self,const Unk_Vec4* center,
                                  const Unk_NavControl* source,float inner,float radius)
{
    if (!source) return nullptr;
    Unk_NavId ids[256]={};
    auto handles=(NavPolyHandle*)ids;
    Unk_Vec4 positions[256];
    Unk_NavMeshHandle mesh;
    sub_08990b0(&mesh,sub_08990d0(&source->m_hMesh));
    Unk_ReachablePolysParams params={};
    params.field_00=*center;
    params.m_radius=radius;
    params.m_yThreshold=2;
    params.field_18=1000;
    params.field_20[0]=mesh.m_id;
    params.field_30=g_1133080;
    params.field_34=source->field_2c;
    params.field_38=~0u;
    params.field_3c=1u<<(source->field_34&31);
    params.field_44=0xffbbbbbb;
    auto count=sub_088dd00(handles,positions,256,&params);
    if (!count) return nullptr;
    float innerSq=inner*inner;
    for (U32 i=0;i<count;i++) {
        auto poly=sub_08991d0(handles+i);
        if (!poly) continue;
        if (sub_01abba0(self,poly)) {
            handles[i]=NavPolyHandle(nullptr);
            continue;
        }
        auto mesh=meshOf(poly);
        auto local=center->m-mesh->m_50.m;
        for (U32 j=0;j<poly->m_numAdjacent;j++) {
            float x=local[0]-poly->m_verts[j][0];
            float z=local[2]-poly->m_verts[j][2];
            if (innerSq<x*x+z*z) break;
            if (j+1==poly->m_numAdjacent) handles[i]=NavPolyHandle(nullptr);
        }
    }
    return sub_01abfb0(self,handles,count);
}

// @func 0x001abfb0
Unk_NavPoly* sub_01abfb0(Unk_PolyHistory*,NavPolyHandle* handles,U32 count)
{
    if (!count) return nullptr;
    float cumulative[256];
    float sum=0;
    for (U32 i=0;i<count;i++) {
        auto poly=sub_08991d0(handles+i);
        float area=poly ? sub_0884f50(poly).m[0] : 0;
        sum+=area;
        cumulative[i]=sum;
    }
    float selected=sub_0104ae0(0,sum);
    for (U32 i=0;i<count;i++) if (cumulative[i]>=selected) return sub_08991d0(handles+i);
    return nullptr;
}

// @func 0x001ac0c0
void sub_01ac0c0() {} // single ret
