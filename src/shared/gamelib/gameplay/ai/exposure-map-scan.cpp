// TU 995. Module gamelib/gameplay/ai inferred from adjacent TUs and call targets.

// Reconstruction by player8.
#include "unk/player-tu0995-extra.h"

#include "unk/corelib-memory.h"
#include "unk/assert.h"
#include "unk/job.h"
using namespace ExposureDetail;
#define SCAN_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/exposure-map-scan.cpp"
static Unk_JobNameRecord g_16e4310;
struct ScanLine {
    unsigned fixed,begin,end,axis;
    Unk_Vec4 origin;
    float cellSize,heightScale;
    bool debug;
};
static_assert(sizeof(ScanLine)==0x30,"scan line");

// @func 0x00096ee60
void ExposureMapScanJob(uint64_t arg)
{
    auto buffers = reinterpret_cast<Argument*>(arg)->buffers;
    auto& line = *static_cast<ScanLine*>(buffers[0].data);
    auto meta = static_cast<Metadata*>(buffers[1].data);
    auto out = static_cast<Unk_Bitmap2d128*>(buffers[2].data);
    const uint8_t* maps[8] = {};
    for (int i=0; i<meta->count; ++i) maps[i] = static_cast<uint8_t*>(buffers[3+i].data);
    if (line.axis==1) {
        for (unsigned j=line.begin; j<=line.end; ++j) sub_096f4a0(line.fixed,j,meta,maps,out);
    } else if (line.axis==2) {
        for (unsigned j=line.begin; j<=line.end; ++j) sub_096f4a0(j,line.fixed,meta,maps,out);
    } else RECON_ASSERT(false,"Unknown exposure map scan type",SCAN_FILE,"ExposureMapScanJob",0x2a0);
}

// @func 0x00096ef90
void sub_096ef90(Unk_ExposureMapMgr* m, void** maps, uint32_t* sizes)
{
    Unk_AllocContext ctx = {11};
    auto lines = new(&ctx,16) ScanLine[4];
    auto args = new(&ctx) Argument[4];
    auto desc = new(&ctx,64) Unk_JobDesc[4];
    auto& meta = metadata(m);
    for (int i=0; i<4; ++i) {
        auto& line = lines[i];
        int limits[] = {minX(m),maxX(m),minZ(m),maxZ(m)};
        for (auto& v : limits) v = imin(127,imax(v,0));
        // Two switches on the scan side, each asserting with no expression text (NULL). After the
        // second assert the line keeps its unclipped range and no axis.
        switch (m->field_2084) {
        case 0: case 1: case 2: case 3: line.fixed = limits[m->field_2084]; break;
        default:
            RECON_ASSERTF(false,nullptr,SCAN_FILE,"KickScanJobs",0x2f8,"Invalid exposure map scan job index");
        }
        line.begin = 32*i;
        line.end = 32*(i+1);
        switch (m->field_2084) {
        case 0: case 1:
            line.axis = 1;
            line.begin = imax(line.begin,limits[2]);
            line.end = imin(line.end,limits[3]);
            break;
        case 2: case 3:
            line.axis = 2;
            line.begin = imax(line.begin,limits[0]);
            line.end = imin(line.end,limits[1]);
            break;
        default:
            RECON_ASSERTF(false,nullptr,SCAN_FILE,"KickScanJobs",0x30c,"Invalid exposure map scan job index");
        }
        line.origin = origin(m);
        line.cellSize = .5f;
        line.heightScale = .125f;
        line.debug = g_15207a0[0x3f];
        auto& arg = args[i];
        arg.mask = 0;
        arg.set(0,&line,sizeof(line));
        arg.set(1,&meta,sizeof(meta));
        arg.set(2,static_cast<Unk_Bitmap2d128*>(m->field_2050)+i,0x800);
        for (int j=0; j<meta.count; ++j) arg.set(j+3,maps[j],sizes[j]);
        desc[i] = {ExposureMapScanJob,reinterpret_cast<uint64_t>(&arg),{},0};
    }
    m->field_2024 = 4;
    sub_0c6ad30(desc,4,&at<Unk_JobHandle*>(m,0x2030),"",0,"",4,63);
    ++m->field_2084;
}

// @func 0x00096f4a0
void sub_096f4a0(int targetX, int targetZ, const ExposureDetail::Metadata* meta, const uint8_t** maps, Unk_Bitmap2d128* out)
{
    int x=meta->x, z=meta->z;
    int dx = targetX-x, dz = targetZ-z;
    int sx = (dx>0)-(dx<0), sz = (dz>0)-(dz<0);
    dx *= sx;
    dz *= sz;
    int steps = imax(1,imax(dx,dz)), error = dx-dz;
    if (steps>128 || !meta->count) return;
    auto sample = [&](int j) {
        int u = x+meta->offsetX[j], v = z+meta->offsetZ[j];
        if (unsigned(u)>=unsigned(meta->width[j]) || unsigned(v)>=unsigned(meta->depth[j])) return 0;
        return int(maps[j][v*meta->width[j]+u]);
    };
    // Each SIMD lane tracks one height layer's projected visibility interval.
    struct Layer {
        float lo,hi,loSlope,hiSlope;
        bool present,above;
    } layers[8];
    for (int j=0; j<meta->count; ++j) {
        int h = sample(j)&127;
        layers[j] = {-100,100,0,0,h>0,h>0 && h-meta->offsetY[j]>meta->y};
    }
    for (int step=1; step<=steps; ++step) {
        int twice = 2*error;
        if (twice > -dz) { x += sx; error -= dz; }
        if (twice < dx) { z += sz; error += dx; }
        int cells[8];
        float targetY = 0;
        bool found = false;
        for (int j=0; j<meta->count; ++j) {
            int cell = cells[j] = sample(j);
            if (!found && (cell&128)) {
                targetY = (cell&127)-meta->offsetY[j]+meta->lift[0];
                found = true;
            }
        }
        // Fallback takes the first nonzero lane of each group of four.
        if (!found) {
            for (int j=0; j<meta->count; ++j) {
                if (!cells[j]) continue;
                targetY = (cells[j]&127)-meta->offsetY[j]+meta->lift[0];
                j |= 3;
            }
        }
        bool blocked = false, stop = false;
        for (int j=0; j<meta->count; ++j) {
            auto& layer = layers[j];
            bool now = cells[j]!=0;
            float h = (now ? (cells[j]&127) : -1)-meta->offsetY[j];
            if (!layer.present && now) layer.above = h>targetY;
            if (layer.present && now) {
                float slope = (meta->y-h)/step;
                if (!layer.above && layer.lo<h) { layer.lo=h; layer.loSlope=slope; }
                if (layer.above && h<layer.hi) { layer.hi=h; layer.hiSlope=slope; }
            }
            if (targetY<layer.lo || layer.hi<targetY) blocked = true;
            layer.present = now;
            layer.lo -= layer.loSlope;
            layer.hi -= layer.hiSlope;
            if (layer.lo>=100 || layer.hi<=-100) stop = true;
        }
        if (found && !blocked && unsigned(x|z)<128) {
            unsigned index = z*128+x;
            out->words[index>>6] |= 0x8000000000000000ull>>(index&63);
        }
        if (stop) break;
    }
}

// @func 0x000970260
void sub_0970260()
{
    sub_0002570(&g_16e4310,"ExposureMapScanJob",ExposureMapScanJob);
}
