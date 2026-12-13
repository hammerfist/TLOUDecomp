// TU 651, 0x066de00..0x066e463, 1 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

#include "unk/level.h"
void* operator new(size_t);
extern float g_15203a4,g_15203a8,g_15203b8;
float g_1600ecc,g_1600ed0;
U8 g_1600ed4,g_1600ed5,g_1600ed6,g_1600ed7,g_1600ed8,g_1600ed9,g_1600eda,g_1600edb,g_1600edc,g_1600edd;
U8 g_1601010,g_1601011,g_1601012,g_1601013,g_1601014,g_1601015,g_1601016,g_1601017,g_1601018;

// @func 0x0066de00
void sub_066de00(Unk_DMenu* parent)
{
    auto m=(Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(m,"Rail Vehicles (Convoy)",0,0);
    auto check=[m](const char* name,U8& flag) {
        auto item=(Unk_DMenuItem*)operator new(0xa0);
        sub_0a29830(item,name,(bool*)&flag);
        sub_0a2dcc0(m,item);
    };
    auto gap=[m]() {
        auto item=(Unk_DMenuItem*)operator new(0x90);
        sub_0a29510(item);
        sub_0a2dcc0(m,item);
    };
    auto slider=[m](const char* label,int width,const char* fmt,float& value,float max,float step,float fine) {
        auto item=(Unk_DMenuItem*)operator new(0xc8);
        sub_0a2b960(item,label,sub_0a2bbd0,width,fmt,&value);
        sub_0a2bc70(item,0,max);
        sub_0a2bce0(item,step,fine);
        sub_0a2dcc0(m,item);
    };
    check("Don't Spawn Vehicle Riders",g_1600ed5);
    check("Disable Vehicle Animation",g_1600edb);
    check("Disable Animation Speed Scaling",g_1600edc);
    check("Disable Ground Hug",g_1601010);
    check("Disable Tire Particles",g_1601011);
    gap();
    check("Freeze Vehicle Positions",g_1600ed4);
    slider("Global Vehicle Speed Multiplier",7,"%7.1f",g_15203a4,50,1,0.1f);
    gap();
    slider("Ground Hug 'Up' Spring",6,"%7.1f",g_15203b8,1000,25,1);
    slider("Min Sine For Turns",7,"%7.2f",g_1600ecc,1,0.1f,0.01f);
    slider("Turn Intensity",7,"%7.1f",g_15203a8,20,1,0.1f);
    slider("Turn Spring",7,"%7.1f",g_1600ed0,200,2,0.5f);
    gap();
    check("Draw Per-Vehicle Info",g_1600ed9);
    check("Draw Per-Vehicle Anim Info",g_1600eda);
    check("Draw AP References",g_1600ed6);
    check("Draw Foliage Pusher Sphere",g_1600ed7);
    check("Debug Spline Tracker",g_1600ed8);
    check("Draw Ray Casts",g_1601017);
    check("Draw Wheel Transforms",g_1601015);
    check("Draw Wheel Transforms (Pre Ground Hug)",g_1601018);
    check("Draw Ground Hug Contacts",g_1601012);
    check("Draw Ground Hug On Top",g_1601014);
    check("Draw Particle Debug",g_1601013);
    gap();
    check("Debug Steering",g_1600edd);
    check("Disable Procedural Wheels",g_1601016);
    auto item=(Unk_DMenuItem*)operator new(0xa0);
    sub_0a2cdc0(item,"Rail Vehicles...",m,nullptr,0);
    sub_0a2dcc0(parent,item);
}
