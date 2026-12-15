extern "C" double _Sin(double, unsigned, int); // 0x37d190 sets both integer arguments
// net.cpp, TU394. Supplemental functions, including the shared view cone test.
#include "unk/net-extra.h"

// @func 0x0037d190
float sub_037d190(double lat1,double lon1,double lat2,double lon2)
{
    const double radians=0.01745329238474369;
    double a=lat1*radians,b=lat2*radians;
    double x=_Sin((b-a)*0.5,0,0),y=_Sin((lon2-lon1)*radians*0.5,0,0);
    double h=x*x+_Sin(a,1,0)*_Sin(b,1,0)*(y*y);
    return float(__builtin_atan2(__builtin_sqrt(h),__builtin_sqrt(1.0-h))*12756.400390625);
}

// @func 0x0037d3c0 sym=_Z11sub_037d3c0PKcS0_S0_Pv
I32 sub_037d3c0(const char* root,const char* dir,const char* name,void* progress)
{
    char url[256],archive[256],target[256];
    sprintf(url,"%s/%s/%s.psarc.crypt",root,dir,name);
    sprintf(archive,"%s/%s/%s.psarc",sub_0809680(&g_1647420),dir,name);
    sprintf(target,"%s/%s/%s",sub_0809680(&g_1647420),dir,name);
    int64_t stamp;
    int err=sub_09912f0(url,&stamp);
    if (err<0) return err;
    auto& fs=g_1743038;
    Unk_FileStat st;
    if (fs.sub_0a488c0(target,&st)<=0 && st.field_10==U64(stamp)) return 1;
    err=fs.sub_0a48070(target);
    if (err>0 && err!=2) return err;
    err=(I32)(intptr_t)sub_0991aa0(archive,url,sub_0997a20(),nullptr,progress);
    if (err<0) return err;

    Unk_ArchiveMount mount={};
    char point[256],member[256],temp[256];
    sprintf(point,"%s/%s/%s",sub_0809680(&g_1647420),dir,name);
    fs.sub_0a486f0(archive,point,&mount,true);
    sprintf(member,"%s/%s/%s/%s",sub_0809680(&g_1647420),dir,name,name);
    I32 in=0,out=0;
    err=fs.sub_0a489b0(member,&in,0,0);
    if (err>0) {
        fs.sub_0a48830(&mount);
        return err;
    }
    auto closeSource=[&]() {
        fs.sub_0a48ab0(in);
        fs.sub_0a48830(&mount);
    };
    err=fs.sub_0a48b00(in,&st);
    if (err<=0) {
        strcpy(temp,target);
        strcpy(temp+strlen(temp),".dl");
        err=fs.sub_0a489b0(temp,&out,0x241,0);
    }
    if (err>0) {
        closeSource();
        return err;
    }
    int64_t size;
    U8 buf[4096];
    do {
        err=fs.sub_0a48c00(in,buf,sizeof buf,&size,1,0);
        if (err>0) {
            closeSource();
            fs.sub_0a48ab0(out);
            return err;
        }
        err=fs.sub_0a48d30(out,buf,size,0);
        if (err>0) {
            closeSource();
            fs.sub_0a48ab0(out);
            fs.sub_0a48070(temp);
            return err;
        }
    } while (size>=4096);
    fs.sub_0a48ab0(out);
    closeSource();
    fs.sub_0a48070(archive);
    err=sceKernelRename(temp,target);
    if (err<0) {
        fs.sub_0a48070(temp);
        return err;
    }
    Unk_KernelTimeval times[2]={{stamp,0},{stamp,0}};
    err=sceKernelUtimes(target,times);
    if (err<0) {
        fs.sub_0a48070(target);
        return err;
    }
    return 0;
}

// Single ret instruction.
// @func 0x0037dc40
void sub_037dc40() {}

// @func 0x0037ddb0
U32 sub_037ddb0(Locator* out,U32 max)
{
    U32 count=0;
    for (I32 i=0;i<2;++i) {
        auto p=GetPlayer(i);
        if (!p) continue;
        Locator view=sub_074a020(*(I32*)((U8*)p+0x27d4));
        if (count>=max) break;
        out[count++]=view;
    }
    if (Unk_NetIsNetGame()) {
        for (U32 i=0;i<sub_03ee2b0(g_15d5d40);++i) {
            auto t=sub_03ec900(g_15d5d40,i);
            if (!t) continue;
            Process* p=Unk_ProcessFromHandle(t->field_08,t->field_10);
            if (!p || !sub_03aded0(p)) continue;
            BoundFrame frame;
            float fov;
            if (sub_03919c0((U8*)p+0x1030,&frame,&fov)) {
                Locator view=frame.GetLocatorWs();
                if (count>=max) break;
                out[count++]=view;
            }
        }
    }
    return count;
}

// @func 0x0037dff0
bool sub_037dff0(const Unk_Vec4* point,const float* angle,const Locator* views,U32 count)
{
    // One static cosine (0x15986f0, guard 0x1598700) shared with the inlined caller.
    static const float limit=cosf(*angle*0.01745329238474369f);
    const float* p=(const float*)point;
    for (U32 i=0;i<count;++i) {
        const float* pos=(const float*)&views[i].m_pos;
        const float* q=(const float*)&views[i].m_rot;
        float x=p[0]-pos[0],y=p[1]-pos[1],z=p[2]-pos[2];
        float norm=x*x+y*y+z*z;
        float inv=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(norm)));
        inv+=0.5f*inv*(1.f-inv*inv*norm);
        if (norm>1.e-30f) {
            x*=inv; y*=inv; z*=inv;
        } else x=y=z=0;
        float dx=2.f*(q[0]*q[2]+q[3]*q[1]);
        float dy=2.f*(q[1]*q[2]-q[3]*q[0]);
        float dz=1.f-2.f*(q[0]*q[0]+q[1]*q[1]);
        if (x*dx+y*dy+z*dz>limit) return true;
    }
    return false;
}

// @func 0x0037e1a0
bool sub_037e1a0(const Unk_Vec4* point,const float* angle)
{
    Locator views[64];
    U32 count=sub_037ddb0(views,64);
    return sub_037dff0(point,angle,views,count);
}

// @func 0x0037e370
void sub_037e370(void* p) { sub_0c81050(p); }

// @func 0x0037e380
void sub_037e380(void*,U32 module)
{
    if (module==0xd006e7b5) sub_03380e0();
    else if (module==0x4240ef2e) {
        sub_03380e0();
        g_15d1a58.Refresh();
        sub_0402be0(g_15dd368);
        Process* players[8];
        I32 count=sub_037dc60(players,8);
        for (I32 i=0;i<count;++i) ((PlayerBase*)players[i])->sub_046c030();
    }
}
