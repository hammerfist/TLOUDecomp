// TU 1436, 0xc21660..0xc22b40 (10 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00c21660 sym=_ZL11sub_0c21660PcmPKcz
// @func 0x00c21720 sym=_ZL11sub_0c21720PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c21660, sub_0c21720)

#include "unk/draw-stats.h"
using namespace DrawStats1436;

// @func 0x00c21840
void sub_0c21840(Histogram* h,float fps) {
    unsigned bin=unsigned((fps<0 ? 0.f : fps)+.5f);
    ++h->bins[bin>30 ? 30 : bin];
    ++h->count;
}

// @func 0x00c21870
void sub_0c21870(Counters* c) {
    for (auto& v:c->value) v=0;
    enabled();
    unlock(*c);
}

// @func 0x00c218a0
void sub_0c218a0(Stats* s) {
    for (auto& f:s->frames) sub_0c224b0(&f);
    s->histogram={};
    s->seconds=s->fps=0;
    s->lastFrame=s->framesSeen=0;
}

// @func 0x00c21930
void sub_0c21930(Stats* s) {
    enabled();
    ++s->framesSeen;
    uint64_t ticks=__rdtsc()-g_1b76778;
    float now=float(ticks/g_153d958)+float(ticks%g_153d958)/float(g_153d958);
    if (now>s->seconds+.5f) {
        s->fps=float(s->framesSeen-s->lastFrame)/(now-s->seconds);
        s->lastFrame=s->framesSeen;
        s->seconds=now;
        sub_0c21840(&s->histogram,s->fps);
    }
}

// @func 0x00c21a70
void sub_0c21a70(Stats* s,Unk_WindowContext* win) {
    unsigned x=coord(0x3c)+40,y=coord(0x40)+200;
    sub_0badd90(win,x,y,0xfff02000,"Framerate Histogram (FPS:percentage)");
    unsigned row=1,col=0;
    for (int i=30;i>0;--i) {
        float percent=float(s->histogram.bins[i])*100.f/float(s->histogram.count);
        if (percent>.05f) {
            sub_0badd90(win,x+112*col,y+16*row,0xffd01800,"%2d:%4.1f%%",i,percent);
            if (++col==10) { col=0; ++row; }
        }
    }
}
// The first bytes overlap another epilogue in this image. Arguments inferred
// from the FPS load and the window pointer used by all text calls.

// @func 0x00c21bd0
void sub_0c21bd0(Stats* s,Unk_WindowContext* win) {
    const unsigned left=coord(0x3c)+10,bottom=coord(0x48);
    const float scale=*(float*)&g_153d930;
    const unsigned color=0xff00a0a0;
    sub_0bade40(win,color,"%6.2f fps (%6.2f ms, %6.2f %%)",left,bottom-224,scale,scale,
                s->fps,1000.f/s->fps,6000.f/s->fps);
    Counters total;
    unlock(total);
    sub_0c21870(&total);
    sub_0c21870(&total);
    const char* labels[]={"PASS","vis-passes","draw-passes","vis instances","submitted submeshes",
                          "drawn submeshes","Mverts","Mtris"};
    auto y=[&](int row){ return float(bottom-206+18*row); };
    for (int row=0;row<8;++row)
        sub_0bade40(win,color,labels[row],left,y(row),scale,scale);
    unsigned column=1;
    auto x=[&](){ return float(left+int(50.f+scale*(120.f*column))); };
    auto counts=[&](const Counters& c) {
        for (int j=0;j<3;++j) sub_0bade40(win,color,"%8d",x(),y(j+3),scale,scale,int(c.value[j]));
    };
    for (int i=0;i<27;++i) {
        auto& pass=s->frames[(s->current+3)&3].passes[i];
        auto& c=pass.counters;
        if (!(c.value[0]|c.value[1]|c.value[2]|c.value[3]|c.value[4])) continue;
        char name[9];
        sub_0c84080(g_14f2ce0[i],name,sizeof(name));
        sub_0bade40(win,color,"%8s",x(),y(0),scale,scale,name);
        sub_0bade40(win,color,"%8d",x(),y(1),scale,scale,int(pass.visible));
        sub_0bade40(win,color,"%8d",x(),y(2),scale,scale,int(pass.drawn));
        counts(c);
        sub_0bade40(win,color,"%8.3f",x(),y(6),scale,scale,float(c.value[4])/1048576.f);
        sub_0bade40(win,color,"%8.3f",x(),y(7),scale,scale,float(c.value[3]/3)/1048576.f);
        add(total,c);
        ++column;
    }
    sub_0bade40(win,color,"%8s",x(),y(0),scale,scale,"TOTAL");
    counts(total);
    float verts=float(total.value[4]),tris=float(total.value[3]/3),drawn=float(total.value[2]);
    sub_0bade40(win,color,"%8.4f %7.2f",x(),y(6),scale,scale,verts/1048576.f,verts/drawn);
    sub_0bade40(win,color,"%8.4f %7.2f",x(),y(7),scale,scale,tris/1048576.f,tris/drawn);
}

// @func 0x00c224b0
void sub_0c224b0(Frame* frame) {
    for (auto& p:frame->passes) {
        unlock(p.counters);
        p.field_50=0;
        for (auto& v:p.counters.value) v=0;
        unlock(p.counters);
    }
    enabled();
    frame->header[0]=frame->header[1]=0;
    for (auto& p:frame->passes) {
        p.visible=p.drawn=0;
        sub_0c21870(&p.counters);
    }
}

// @func 0x00c22ab0
void sub_0c22ab0() { sub_0c218a0((Stats*)g_1a9d720); }
