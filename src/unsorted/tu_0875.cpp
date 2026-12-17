// TU 875. Module gamelib/gameplay/ai/agent inferred from adjacent TUs and call targets.

// Reconstruction by player8.
#include "unk/player-tu0875-extra.h"

#include <stdarg.h>
#include "unk/startup.h"
#include "unk/ndlib-util.h"

extern "C" int vsprintf(char*,const char*,va_list);
Process* sub_0a76fa0(const Unk_Vec4*,void*,const char*,float);

static void NavLogMessage(const char* msg)
{
    sub_0c84610(6);
    sub_0c84a70("AI: ");
    sub_0c84610(6);
    sub_0c84a70(msg);
}

// @func 0x0008737d0
void sub_08737d0(const char* fmt, ...)
{
    char msg[512];
    va_list args;
    va_start(args,fmt);
    vsprintf(msg,fmt,args);
    va_end(args);
    NavLogMessage(msg);
    sub_0bedc00(msg);
}

// @func 0x0008738d0
void sub_08738d0(const EntitySpawner* spawner, const char* fmt, ...)
{
    char msg[512];
    va_list args;
    va_start(args,fmt);
    vsprintf(msg,fmt,args);
    va_end(args);
    NavLogMessage(msg);
    auto point = sub_0795d20(spawner).m_pos;
    sub_0a76fa0(&point,spawner->m_pLevel,msg,0.f);
}

// @func 0x000873a00
void sub_0873a00()
{
    // Single ret, no direct callers to establish parameters.
}

// @func 0x000873a10
void sub_0873a10(void* obj)
{
    // No direct callers. Slot +0x30 is a tail call for a non-null object.
    typedef void (*Callback)(void*);
    if (obj) (*(Callback**)obj)[6](obj);
}

// @func 0x000873a20
Unk_Vec4 sub_0873a20(uint32_t index, float alpha)
{
    // Debug palette: a function-local table of 17 colours (0x167b000, guard 0x167b110),
    // built on the first call with that call's alpha in every w; later alphas are ignored.
    static const float palette[17][4] = {
        { .8f, .6f, .8f, alpha }, { 0.f, 1.f, .3f, alpha }, { 1.f, .5f, 0.f, alpha },
        { 1.f, .3f, .3f, alpha }, { .6f, .6f, 1.f, alpha }, { 0.f, 1.f, 0.f, alpha },
        { 0.f, 1.f, 1.f, alpha }, { 1.f, 0.f, 1.f, alpha }, { 1.f, 1.f, 0.f, alpha },
        { .6f, 1.f, .6f, alpha }, { .6f, 1.f, 1.f, alpha }, { 1.f, .6f, 1.f, alpha },
        { 1.f, 1.f, .6f, alpha }, { 0.f, .7f, 0.f, alpha }, { 0.f, .7f, .7f, alpha },
        { .7f, 0.f, .7f, alpha }, { .7f, .7f, 0.f, alpha },
    };
    return Unk_Vec4(_mm_loadu_ps(palette[index % 17]));
}
