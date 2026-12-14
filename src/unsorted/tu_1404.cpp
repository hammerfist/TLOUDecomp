// TU 1404, 0xc02d10..0xc03ae9 (5 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00c02d10 sym=_ZL11sub_0c02d10PcmPKcz
// @func 0x00c02dd0 sym=_ZL11sub_0c02dd0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c02d10, sub_0c02dd0)

#include "unk/nd-plot.h"
using namespace Plot1404;


// @func 0x00c02ef0
void sub_0c02ef0(Unk_0c02ef0_Rect* r,bool absolute,float x0,float y0,float x1,float y1) {
    if (!absolute) {
        auto display=(int32_t*)&g_179f820;
        x0+=display[15]; x1+=display[15];
        y0+=display[16]; y1+=display[16];
    }
    r->rect[0]=x0; r->rect[1]=y0;
    r->rect[2]=x1; r->rect[3]=y1;
}

// @func 0x00c02f30
void sub_0c02f30(Unk_0c02ef0_Rect* r,const char* name) {
    strncpy(r->label,name,127);
}

// @func 0x00c02f40
void sub_0c02f40(Unk_0c02ef0_Rect* r,Unk_WindowContext* win,Unk_FloatRing* ring,
                  void* counts,const Unk_0c02f40_Style* style) {
    const float left=r->rect[0],top=r->rect[1],right=r->rect[2],bottom=r->rect[3];
    const float width=right-left,height=bottom-top;
    auto sample=[&](int i){ return ring->data[(ring->start+i)%ring->capacity]; };
    float sum=0,peak=0;
    for (int i=0;i<ring->count;++i) {
        float v=sample(i);
        sum+=v;
        peak=peak>v ? peak : v;
    }
    const float avg=sum/ring->count,scale=r->value_04>0 ? r->value_04 : avg*2;
    const auto flags=style->field_04;
    const float lo=style->range[0],hi=style->range[1],step=style->range[2],ticks=style->range[3];
    const bool grid=style->field_11 && step>0;
    const Unk_DebugColor white={1,1,1,1};
    if (flags[4]) sub_0ac50e0(win,0x60202020,left,top,right,bottom);
    if (scale>1.e-6f) {
        auto y=[&](float v) {
            float t=v/scale;
            if (style->field_11) {
                t=(v-lo)/(hi-lo);
                t=t>0 ? (t<1 ? t : 1) : 0;
            }
            return bottom-t*height;
        };
        auto line=[&](unsigned color,float value) {
            float h=y(value);
            sub_0ac4e40(win,color,left,h,right,h);
        };
        if (style->field_00==0 && ring->count>0) {
            float inv=1.f/ring->count;
            for (int i=0;i<ring->count;++i)
                sub_0ac50e0(win,style->color,left+width*i*inv,bottom-1,
                            left+width*(i+1)*inv,y(sample(i)));
        } else if (style->field_00==1 && ring->count>=2) {
            float inv=1.f/(ring->count-1);
            int spread=style->field_10 ? 1 : 0;
            for (int i=0;i<ring->count-1;++i) {
                float a=y(sample(i)),b=y(sample(i+1));
                for (int d=-spread;d<=spread;++d)
                    sub_0ac4e40(win,style->color,left+width*i*inv,a+d,left+width*(i+1)*inv,b+d);
            }
        }
        if (grid)
            for (float v=__builtin_ceilf(lo/step)*step;v<=hi;v+=step) line(0xc0000000,v);
        if (ticks>0) {
            for (float v=__builtin_ceilf(lo/ticks)*ticks;v<=hi;v+=ticks) {
                auto p=printer(left-39,y(v)-7,r->value_18*.75f);
                sub_01e2580(&p,white,"% 5.2f",v);
            }
        }
        if (flags[1]) line(0xff00ff00,avg);
        if (flags[0]) line(0xff0000ff,peak);
    }
    float font=lineHeight(r->value_18);
    if (flags[6]) {
        sub_0ac55d0(win,0xff000000,left,top,right,bottom);
        if (!grid) sub_0ac4e40(win,0xff000000,left,top+font+1,right,top+font+1);
    }
    if (flags[5]) {
        auto title=printer(left+4,top+1,r->value_18);
        sub_01e2580(&title,white,"%s",r->label);
    }
    auto p=printer(left+4,bottom-2*font,r->value_18);
    char meanCount[16]={},maxCount[16]={};
    if (auto c=(CountRing*)counts) {
        uint32_t total=0,max=0;
        for (int i=0;i<ring->count;++i) {
            uint32_t v=c->data[((c->count>0 ? c->start : -1)+i)%c->capacity];
            total+=v;
            if (v>max) max=v;
        }
        snprintf(meanCount,16,"%-5i cnt",int(float(total)/c->count));
        snprintf(maxCount,16,"%-5i cnt",max);
    }
    auto metric=[&](const Unk_DebugColor& color,float v,const char* count,const char* ms,const char* us) {
        if (!r->flag_01) sub_01e2580(&p,color,"%-5.2f %s",v,count);
        else if (v>.0002f) sub_01e2580(&p,color,ms,v*1000.f,count);
        else sub_01e2580(&p,color,us,v*1000000.f,count);
    };
    if (flags[3]) metric({0,1,0,1},avg,meanCount,"Avg: %-5.2f ms %s","Avg: %-5.2f us %s");
    if (flags[2]) metric({1,0,0,1},peak,maxCount,"Max: %-5.2f ms %s","Max: %-5.2f us %s");
}
