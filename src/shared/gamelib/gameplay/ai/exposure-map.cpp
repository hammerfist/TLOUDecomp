// shared/src/gamelib/gameplay/ai/exposure-map.cpp (TU 866, 0x84e320..0x852a4b, 17 functions).
// Reconstruction by o55-gai-3.  Path from the assert strings (unique-cpp-path-string).
//
// Exposure map manager (types in unk/search-map.h): 16 request entries keyed by a non-zero id,
// the 'ExposureMapJob' [N] job registered by name in the static initialiser, and the observer /
// height-map passes that feed it.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/job.h"          // Unk_JobNameRecord, sub_0002570
#include "unk/level.h"        // sub_0c81270
#include "unk/process.h"      // Process::m_pHandle, field_8c
#include "unk/search-map.h"
#include "unk/startup.h"      // Unk_AllocContext

inline void* operator new(size_t, void* p) throw() { return p; }   // placement new (no <new> here)

// @func 0x0084e320
// qsort comparator (used by sub_0851b70).  Compares the element addresses themselves, as
// compiled.
int32_t sub_084e320(const void* a, const void* b)
{
    if (a < b)
        return -1;
    return a > b;
}

// @func 0x0084f190
// Init (called from GameInitInternal): free every entry, reset the counters and allocate the
// two work buffers.
void sub_084f190(Unk_ExposureMapMgr* pMgr)
{
    // Q14: Declare the first allocation context up front to keep the counter clears separate.
    Unk_AllocContext ctx0;
    for (int32_t i = 0; i < kMaxExposureMapEntries; i++)
        pMgr->m_entries[i].m_id = 0;
    pMgr->m_lastId = 0;
    pMgr->field_203c = 0;
    pMgr->field_2040 = 0;
    pMgr->field_2084 = -1;
    pMgr->field_2020 = 0;
    pMgr->field_2024 = 0;
    ctx0.field_00 = 0x39;
    pMgr->field_2048 = sub_0c81270(0x800, &ctx0, 0x80);
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x39;
    pMgr->field_2050 = sub_0c81270(0x2000, &ctx1, 0x80);
}

// @func 0x0084f6d0
// Entry of a request id; NULL for id 0 or an unknown id.  No callers in the image.
Unk_ExposureMapEntry* sub_084f6d0(Unk_ExposureMapMgr* pMgr, uint32_t id)
{
    if (id == 0)
        return NULL;
    // Q14: Advance the entry pointer independently of the slot counter.
    auto* entryIt = pMgr->m_entries;
    for (int32_t i = 0; i < kMaxExposureMapEntries; ++i, ++entryIt) {
        if (entryIt->m_id == id)
            return entryIt;
    }
    return NULL;
}

// @func 0x00851b50
// v + (-32, -0, -32, -0) (constant 0x112d600).
Unk_Vec4 sub_0851b50(const Unk_Vec4& v)
{
    return Unk_Vec4(_mm_add_ps(v.m, _mm_setr_ps(-32.0f, -0.0f, -32.0f, -0.0f)));
}

// @func 0x00851f50
// qsort comparator (used by sub_084ff80): ascending by the float at +8.
int32_t sub_0851f50(const void* a, const void* b)
{
    const float fa = ((const float*)a)[2];
    const float fb = ((const float*)b)[2];
    if (fb > fa)
        return -1;
    return fa > fb;
}

// @func 0x00851f80
// Take the first free entry for pOwner (may be NULL): give it the next id and remember the
// owner's process handle.  Returns the id, 0 when every entry is in use.
uint32_t sub_0851f80(Unk_ExposureMapMgr* pMgr, const Process* pOwner)
{
    for (int32_t i = 0; i < kMaxExposureMapEntries; i++) {
        Unk_ExposureMapEntry* pEntry = &pMgr->m_entries[i];
        if (pEntry->m_id != 0)
            continue;
        pEntry->m_id = ++pMgr->m_lastId;
        Unk_ProcessHandleRec* pRec = NULL;
        uint32_t ownerId = 0;
        if (pOwner) {
            pRec = pOwner->m_pHandle;
            ownerId = pOwner->field_8c;
        }
        pEntry->m_pOwnerRec = pRec;
        pEntry->m_ownerId = ownerId;
        pEntry->field_1d8 = false;
        return pMgr->m_lastId;
    }
    return 0;
}

// @func 0x00852540
// Free the entry of a request id.  False for id 0 or an unknown id.
bool sub_0852540(Unk_ExposureMapMgr* pMgr, uint32_t id)
{
    if (id == 0)
        return false;
    for (int32_t i = 0; i < kMaxExposureMapEntries; i++) {
        if (pMgr->m_entries[i].m_id == id) {
            pMgr->m_entries[i].m_id = 0;
            pMgr->m_entries[i].field_1d8 = false;
            return true;
        }
    }
    return false;
}

// @func 0x008526e0
// Constructor (member constructors only; see the header).
Unk_ExposureMapMgr::Unk_ExposureMapMgr()
    : field_2000(0)
{
}

// Job-name record of ExposureMapJob (.bss 0x1678bf0).
static Unk_JobNameRecord g_1678bf0;

// @func 0x00852a20
// Static initialiser: register the job entry point by name, then construct the manager.
void sub_0852a20(void)
{
    sub_0002570(&g_1678bf0, "ExposureMapJob", ExposureMapJob);
    new (&g_1678cb0) Unk_ExposureMapMgr();
}

// Reconstruction by player8.
#include "unk/player-tu0866-extra.h"

#include <math.h>
#include "unk/corelib-memory.h"
#include "unk/assert.h"

#define EXPOSURE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/exposure-map.cpp"
using namespace ExposureDetail;
extern "C" void qsort(void*,size_t,size_t,int (*)(const void*,const void*));
bool sub_08990f0(const Unk_NavMeshHandle*);
void sub_0bf8af0(Unk_Bitmap2d128*,const Unk_Bitmap2d128*,const Unk_Bitmap2d128*);
void sub_0007af0(char*,const char*,...);
Unk_Vec4 sub_0cd1360(float,float,float,int);

static bool HasMesh(Unk_ExposureMapMgr* m,Unk_NavMesh* mesh)
{
    for (unsigned i=0; i<meshCount(m); ++i)
        if (sub_08990d0(&handle(m,i)) == mesh) return true;
    return false;
}

static __m128 ExposureDirection(const Unk_ExposureMapObserver& obs)
{
    __m128 v = UnkQ_Rotate(obs.m_rot.m,_mm_setr_ps(0,0,1,0));
    v[1] = 0;
    auto n = UnkV_Dot3(v,v);
    return n[0]>1.e-30f ? _mm_mul_ps(v,UnkV_RsqrtNR(n)) : _mm_setzero_ps();
}

// @func 0x00084e340
void ExposureMapJob(uint64_t arg)
{
    auto buffers = reinterpret_cast<Argument*>(arg)->buffers;
    auto& work = *static_cast<Work*>(buffers[0].data);
    auto& meta = *static_cast<Metadata*>(buffers[1].data);
    auto out = static_cast<Unk_Bitmap2d128*>(buffers[2].data);
    RECON_ASSERT(out,"pOutputExposureMap != NULL",EXPOSURE_FILE,"ExposureMapDoWork",0x169);
    auto sample = [&](int layer,int x,int z) {
        x += meta.offsetX[layer];
        z += meta.offsetZ[layer];
        if (unsigned(x)>=unsigned(meta.width[layer]) || unsigned(z)>=unsigned(meta.depth[layer])) return 0;
        auto map = static_cast<uint8_t*>(buffers[layer+3].data);
        return int(map[z*meta.width[layer]+x]);
    };
    for (int target=work.begin; target<work.end; ++target) {
        unsigned index = work.row*128+target;
        auto& word = out->words[index>>6];
        uint64_t bit = 0x8000000000000000ull>>(index&63);
        if (word & bit) continue;
        RECON_ASSERT(meta.count>=meta.baseCount,"numHeightMaps >= numBaseHeightMaps",
                     EXPOSURE_FILE,"CastHeightMapRay",0x70);
        RECON_ASSERT(meta.count<=8,"vectorCount <= kMaxNumHeightVector",
                     EXPOSURE_FILE,"CastHeightMapRay",0x7f);
        // The SIMD loop uses the first layer with the high bit set as
        // the reference height for the endpoint on all overlapping maps.
        int layer = 0, value = 0;
        for (; layer<meta.count; ++layer) {
            value = sample(layer,target,work.row);
            if (value&128) break;
        }
        if (layer==meta.count) continue;
        int ground = (value&127)-meta.offsetY[layer];
        int x=meta.x, z=meta.z;
        int dx = target-x, dz = work.row-z;
        int sx = (dx>0)-(dx<0), sz = (dz>0)-(dz<0);
        dx *= sx;
        dz *= sz;
        int steps = imax(1,imax(dx,dz)), error = dx-dz;
        bool present[8], above[8];
        for (int j=0; j<meta.count; ++j) {
            int h = sample(j,x,z)&127;
            present[j] = h!=0;
            above[j] = meta.y+meta.offsetY[j]>h;
        }
        bool clear = true;
        for (int step=1; step<=steps && clear; ++step) {
            int twice = 2*error;
            if (twice > -dz) { x += sx; error -= dz; }
            if (twice < dx) { z += sz; error += dx; }
            for (int j=0; j<meta.count; ++j) {
                int cell = sample(j,x,z);
                int start = meta.y+meta.offsetY[j];
                int end = ground+meta.offsetY[j]+meta.lift[j];
                bool side = (steps-step)*start+step*end > steps*(cell&127);
                if (cell && present[j] && above[j]!=side) {
                    clear = false;
                    break;
                }
                present[j] = cell!=0;
                above[j] = side;
            }
        }
        if (clear) word |= bit;
    }
}

// @func 0x00084f2d0
void sub_084f2d0(Unk_ExposureMapMgr* m)
{
    auto entry = sub_084f6d0(m,m->field_2040);
    if (!entry) {
        if (!sub_084f810(m) || !sub_084ff80(m)) return;
        entry = sub_084f6d0(m,m->field_2040);
        if (!entry) return;
    }
    void* maps[8];
    uint32_t sizes[8];
    for (int i=0; i<metadata(m).count; ++i) {
        auto mesh = sub_089a560(g_1520860,handle(m,i).m_id);
        if (!mesh) {
            if (sub_084f810(m)) sub_084ff80(m);
            return;
        }
        auto volume = mesh->m_pVolume;
        maps[i] = reinterpret_cast<uint8_t*>(volume)+0x20;
        sizes[i] = (volume->m_sizeX*volume->m_sizeZ+15)&~15u;
    }
    if (g_15207a0[0x40])
        KickOldJobs(m,maps,sizes,at<Unk_ExposureMapRequest>(entry,0).field_1b4);
    else sub_096ef90(m,maps,sizes);
    if (g_15207a0[0x3f]) {
        char label[64];
        sub_0007af0(label,"%d:%d",at<int>(g_15207a0,0x44),at<int>(g_15207a0,0x48));
    }
}

// @func 0x00084f810
bool sub_084f810(Unk_ExposureMapMgr* m)
{
    unsigned index = (m->field_203c+1)&15;
    while (index!=m->field_203c && !m->m_entries[index].field_1d8)
        index = (index+1)&15;
    auto& entry = m->m_entries[index];
    if (!entry.field_1d8) return false;
    entry.field_1d8 = false;
    m->field_203c = index;
    auto& req = request(m);
    req = at<Unk_ExposureMapRequest>(&entry,0);
    sub_0bf8890(static_cast<Unk_Bitmap2d128*>(m->field_2048));
    for (unsigned i=0; i<4; ++i) sub_0bf8890(static_cast<Unk_Bitmap2d128*>(m->field_2050)+i);
    observer(m) = 0;
    m->field_2040 = entry.m_id;
    meshCount(m) = 0;
    origin(m) = sub_0851b50(req.m_center);
    auto valid = [](Unk_NavMeshHandle& h) -> Unk_NavMesh* {
        auto mesh = sub_08990f0(&h) ? sub_089a560(g_1520860,h.m_id) : nullptr;
        return mesh && mesh->m_pVolume ? mesh : nullptr;
    };
    if (auto mesh = valid(req.m_hMesh))
        sub_08990b0(&handle(m,meshCount(m)++),mesh);
    for (unsigned i=0; i<meshCount(m) && meshCount(m)<8; ++i)
        sub_0851b70(m,sub_08990d0(&handle(m,i)));
    unsigned replace = meshCount(m);
    for (unsigned i=0; i<req.m_numObservers; ++i) {
        auto mesh = valid(req.m_observers[i].m_hMesh);
        if (!mesh || HasMesh(m,mesh)) continue;
        unsigned slot = meshCount(m)<8 ? meshCount(m)++ : --replace;
        sub_08990b0(&handle(m,slot),mesh);
    }
    auto lo = _mm_set1_ps(__FLT_MAX__), hi = _mm_set1_ps(-__FLT_MAX__);
    for (unsigned i=0; i<meshCount(m); ++i) {
        auto mesh = sub_08990d0(&handle(m,i));
        lo = _mm_min_ps(lo,_mm_sub_ps(mesh->m_50.m,mesh->m_60.m));
        hi = _mm_max_ps(hi,_mm_add_ps(mesh->m_50.m,mesh->m_60.m));
    }
    for (int axis=0; axis<=2; axis+=2) {
        float a = lo[axis], b = hi[axis]-64.f;
        float value = origin(m).m[axis];
        value = b<a ? (a+b)*.5f : value<a ? a : value>b ? b : value;
        origin(m).m[axis] = floorf(value*2.f)*.5f;
    }
    return true;
}

// @func 0x00084ff80
bool sub_084ff80(Unk_ExposureMapMgr* m)
{
    auto& meta = metadata(m);
    __builtin_memset(&meta,0,sizeof(meta));
    auto& req = request(m);
    if (observer(m)>=req.m_numObservers) return false;
    auto& obs = req.m_observers[observer(m)];
    Unk_Vec4 pos = obs.m_pos;
    auto mesh = sub_08990f0(&obs.m_hMesh) ? sub_089a560(g_1520860,obs.m_hMesh.m_id) : nullptr;
    if (mesh && mesh->m_pVolume) {
        auto vol = mesh->m_pVolume;
        const int8_t* cells = reinterpret_cast<const int8_t*>(vol)+0x20;
        auto local = _mm_mul_ps(_mm_sub_ps(pos.m,vol->m_min.m),_mm_set1_ps(2));
        int x = imin(imax(0,int(floorf(local[0]))),vol->m_sizeX);
        int z = imin(imax(0,int(floorf(local[2]))),vol->m_sizeZ);
        if (cells[x+z*vol->m_sizeX]>=0) {
            struct Neighbor { int x,z; float cost; };
            float u = local[0]-x, v = local[2]-z;
            float a = u*u, b = (1-u)*(1-u), c = v*v, d = (1-v)*(1-v);
            Neighbor neighbors[8] = {
                {x-1,z-1,a+c},{x,z-1,c},{x+1,z-1,b+c},{x+1,z,b},
                {x+1,z+1,b+d},{x,z+1,d},{x-1,z+1,a+d},{x-1,z,a}
            };
            qsort(neighbors,8,sizeof(Neighbor),sub_0851f50);
            for (auto& n : neighbors) {
                int i = imin(imax(0,n.x),vol->m_sizeX);
                int j = imin(imax(0,n.z),vol->m_sizeZ);
                if (cells[i+j*vol->m_sizeX]>=0) continue;
                pos.m = _mm_add_ps(vol->m_min.m,_mm_mul_ps(_mm_set1_ps(.5f),
                    _mm_setr_ps(i+.5f,local[1],j+.5f,local[1])));
                break;
            }
        }
    }
    auto delta = _mm_sub_ps(pos.m,origin(m).m);
    meta.x = int(floorf(delta[0]*2));
    meta.z = int(floorf(delta[2]*2));
    meta.y = int(floorf(delta[1]*8));
    Unk_NavMeshHandle near[8] = {};
    auto n = sub_089b0d0(g_1520860,pos,8,near);
    meta.count = meshCount(m);
    for (unsigned i=0; i<n && meta.count<8; ++i) {
        unsigned j = 0;
        while (j<meshCount(m) && __builtin_memcmp(&handle(m,j),&near[i],8)) ++j;
        if (j==meshCount(m)) handle(m,meta.count++) = near[i];
    }
    int radius = int(2*obs.field_2c);
    minX(m) = imax(meta.x-radius,0);
    maxX(m) = imin(meta.x+radius,128);
    minZ(m) = imax(meta.z-radius,0);
    maxZ(m) = imin(meta.z+radius,128);
    RECON_ASSERT(meta.count<=8,"m_metaData.m_numHeightMaps <= kMaxHeightMaps",
                 EXPOSURE_FILE,"StartNextObserver",0x3c2);
    auto lo = _mm_add_ps(origin(m).m,_mm_setr_ps(64,0,64,0)), hi = origin(m).m;
    for (int i=0; i<meta.count; ++i) {
        auto current = sub_08990d0(&handle(m,i));
        if (!current) return sub_084f810(m) && sub_084ff80(m);
        auto vol = current->m_pVolume;
        RECON_ASSERT(vol,"pHeightMap",EXPOSURE_FILE,"StartNextObserver",0x3cd);
        if (req.field_1b0 && g_15207a0[0x3f]) {
            sub_0c84610(2);
            sub_0c84640("%d: %s\n",i,current->m_name);
        }
        auto offset = _mm_sub_ps(origin(m).m,vol->m_min.m);
        meta.lift[i] = int(floorf(req.field_184*8+.5f));
        meta.offsetX[i] = int(floorf(offset[0]*2));
        meta.offsetZ[i] = int(floorf(offset[2]*2));
        meta.offsetY[i] = int(floorf(offset[1]*8));
        meta.width[i] = vol->m_sizeX;
        meta.depth[i] = vol->m_sizeZ;
        meta.height[i] = vol->m_sizeY;
        if (unsigned(i)<meshCount(m)) {
            lo = _mm_min_ps(lo,_mm_sub_ps(current->m_50.m,current->m_60.m));
            hi = _mm_max_ps(hi,_mm_add_ps(current->m_50.m,current->m_60.m));
        }
    }
    meta.baseCount = meshCount(m);
    lo = _mm_max_ps(_mm_sub_ps(lo,origin(m).m),_mm_setzero_ps());
    hi = _mm_min_ps(_mm_sub_ps(hi,origin(m).m),_mm_setr_ps(64,0,64,0));
    minX(m) = imax(minX(m),int(floorf(lo[0]*2)));
    minZ(m) = imax(minZ(m),int(floorf(lo[2]*2)));
    maxX(m) = imin(maxX(m),int(floorf(hi[0]*2)));
    maxZ(m) = imin(maxZ(m),int(floorf(hi[2]*2)));
    auto dir = ExposureDirection(obs);
    for (int i=0; i<2; ++i) {
        auto q = sub_0cd1360(0,i ? -obs.field_28 : obs.field_28,0,0);
        auto v = _mm_mul_ps(UnkQ_Rotate(q.m,dir),_mm_set1_ps(float(radius)));
        at<Unk_Vec4>(m,i*16) = v;
        at<float>(m,0x2088+i*4) = v[2]!=0 ? v[0]/v[2] : __FLT_MAX__;
    }
    if (obs.field_28!=0) {
        float c = cosf(obs.field_28);
        for (int axis=0; axis<=2; axis+=2) {
            auto a = at<Unk_Vec4>(m,0).m[axis], b = at<Unk_Vec4>(m,16).m[axis];
            auto& lower = axis ? minZ(m) : minX(m);
            auto& upper = axis ? maxZ(m) : maxX(m);
            int center = axis ? meta.z : meta.x;
            if (c > -dir[axis]) lower = imax(lower,center+imin(0,int(a<b ? a:b)));
            if (c > dir[axis]) upper = imin(upper,center+imax(0,int(a>b ? a:b)))+1;
        }
    }
    m->field_2084 = 0;
    return true;
}

// @func 0x000851200
void KickOldJobs(Unk_ExposureMapMgr* m, void** maps, uint32_t* sizes, int limit)
{
    RECON_ASSERT(unsigned(limit)<=128,"maxNumJobs >= 0 && maxNumJobs <= 128",EXPOSURE_FILE,"KickOldJobs",0x216);
    Unk_AllocContext ctx = {11};
    auto rows = new(&ctx) Work[limit];
    auto args = new(&ctx) Argument[limit];
    auto desc = new(&ctx,64) Unk_JobDesc[limit];
    auto& meta = metadata(m);
    m->field_2020 = 0;
    while (minZ(m)<maxZ(m) && m->field_2020<unsigned(limit)) {
        auto& obs = request(m).m_observers[observer(m)];
        int z = minZ(m)++, a = minX(m), b = maxX(m);
        if (obs.field_28!=0) {
            int dz = z-meta.z;
            float x0 = meta.x+at<float>(m,0x2088)*dz;
            float x1 = meta.x+at<float>(m,0x208c)*dz;
            auto edge = at<Unk_Vec4>(m,0).m;
            if (!dz) {
                float c = cosf(obs.field_28);
                auto dir = ExposureDirection(obs);
                if (c>dir[0]) b = imin(b,meta.x+1);
                if (c>-dir[0]) a = imax(a,meta.x);
            } else if (dz>0) {
                if (x0>=x1 || edge[2]<0) a = imax(a,int(floorf(x1)));
                if (x0>=x1 || edge[2]>=0) b = imin(b,int(__builtin_ceilf(x0))+1);
            } else {
                if (x1>=x0 || edge[2]<=0) a = imax(a,int(floorf(x0)));
                if (x1>=x0 || edge[2]>0) b = imin(b,int(__builtin_ceilf(x1))+1);
            }
        }
        if (a>=b) continue;
        unsigned i = m->field_2020++;
        auto& row = rows[i];
        row.begin = a;
        row.end = b;
        row.row = z;
        row.outputRow = static_cast<uint8_t*>(m->field_2048)+z*16;
        row.origin = origin(m);
        row.cellSize = .5f;
        row.heightScale = .125f;
        row.debug = g_15207a0[0x3f];
        auto& arg = args[i];
        arg.mask = 0;
        arg.set(0,&row,sizeof(row));
        arg.set(1,&meta,sizeof(meta));
        arg.set(2,m->field_2048,0x800);
        for (int j=0; j<meta.count; ++j) arg.set(j+3,maps[j],sizes[j]);
        desc[i] = {ExposureMapJob,reinterpret_cast<uint64_t>(&arg),{},0x20};
    }
    if (m->field_2020)
        sub_0c6ad30(desc,m->field_2020,&at<Unk_JobHandle*>(m,0x2028),"",0,"",4,63);
}

// @func 0x000851810
void sub_0851810(Unk_ExposureMapMgr* m)
{
    if (m->field_2020) {
        auto& counter = at<Unk_JobHandle*>(m,0x2028);
        sub_0c6b090(counter,0,0);
        counter = nullptr;
        m->field_2020 = 0;
    }
    auto map = static_cast<Unk_Bitmap2d128*>(m->field_2048);
    if (m->field_2024) {
        auto& counter = at<Unk_JobHandle*>(m,0x2030);
        sub_0c6b090(counter,0,0);
        counter = nullptr;
        for (unsigned i=0; i<m->field_2024; ++i)
            sub_0bf8af0(map,map,static_cast<Unk_Bitmap2d128*>(m->field_2050)+i);
        m->field_2024 = 0;
    }
    if (g_15207a0[0x40] ? minZ(m)>=maxZ(m) : m->field_2084>=4) {
        ++observer(m);
        sub_084ff80(m);
    }
    if (observer(m)<request(m).m_numObservers) return;
    if (auto entry = sub_084f6d0(m,m->field_2040)) {
        struct Result { Unk_Bitmap2d128* bitmap; void* extra; Unk_Vec4 corner; float size; };
        Result result = {map,nullptr,origin(m),.5f};
        Unk_BoxedValue id = {m->field_2040,0,3}, data = {0,0,9}, empty = {}, ret;
        sub_0becb40(reinterpret_cast<void**>(&data),&result);
        sub_0a71ca0(&ret,nullptr,0,0xa6d1730a,entry->m_pOwnerRec,entry->m_ownerId,&id,&data,&empty,&empty);
    }
    m->field_2040 = 0;
}

// @func 0x000851b70
void sub_0851b70(Unk_ExposureMapMgr* m, Unk_NavMesh* mesh)
{
    struct Candidate { Unk_NavMeshHandle h; float cost; unsigned pad; };
    Candidate candidates[256] = {};
    unsigned count = 0;
    auto add = [&](Unk_NavMeshHandle h,float cost) {
        for (unsigned i=0; i<count; ++i) {
            if (!__builtin_memcmp(&h,&candidates[i].h,sizeof(h))) {
                if (cost<candidates[i].cost) candidates[i].cost = cost;
                return;
            }
        }
        candidates[count++] = {h,cost,0};
    };
    auto& center = request(m).m_center;
    for (unsigned i=0; i<mesh->m_numPolys; ++i) {
        auto poly = &mesh->m_pPolys[i];
        if (poly->m_flags61&32) {
            if (auto other = sub_089bdc0(poly)) {
                Unk_Vec4 nearest;
                add({other->m_meshId},sub_089c660(poly,&nearest,center).m[0]);
            }
        }
        for (auto ap=poly->m_pRegisteredAps; ap; ap=ap->m_pNextRegistered) {
            if (ap->m_type != Unk_ActionPack::kTraversalActionPack) continue;
            auto other = sub_0891af0(ap);
            if (!other || other==mesh) continue;
            Unk_NavMeshHandle h;
            sub_08990b0(&h,other);
            auto d = _mm_sub_ps(ap->m_frame.GetLocatorWs().m_pos.m,center.m);
            add(h,UnkV_Dot3(d,d)[0]);
        }
    }
    qsort(candidates,count,sizeof(Candidate),sub_084e320);
    for (unsigned i=0; i<count && meshCount(m)<8; ++i) {
        auto other = sub_08990d0(&candidates[i].h);
        if (other->m_pVolume && !HasMesh(m,other))
            sub_08990b0(&handle(m,meshCount(m)++),other);
    }
}

// @func 0x000852190
bool sub_0852190(Unk_ExposureMapMgr* m, uint32_t id, const Unk_ExposureMapRequest* req)
{
    auto entry = sub_084f6d0(m,id);
    if (!entry) return false;
    for (unsigned i=0; i<req->m_numObservers; ++i)
        RECON_ASSERTF(req->m_observers[i].field_28 <= 0.f,"params.m_observers[ii].m_coneAngle <= 0.f",
                     EXPOSURE_FILE,"UpdateTask",0x430,
                     "new exposure map doesn't support cone-angle yet, I assume no one need this feature!\n");
    at<Unk_ExposureMapRequest>(entry,0) = *req;
    entry->field_1d8 = true;
    return true;
}
