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
    // Debug palette. Only the first call writes alpha (guard at 0x167b110).
    static const float opacity = alpha;
    if (index%17 < 5) {
        switch (index%17) {
        case 0: return _mm_setr_ps(.8f,.6f,.8f,opacity);
        case 1: return _mm_setr_ps(0,1,.3f,opacity);
        case 2: return _mm_setr_ps(1,.5f,0,opacity);
        case 3: return _mm_setr_ps(1,.3f,.3f,opacity);
        default: return _mm_setr_ps(.6f,.6f,1,opacity);
        }
    }
    unsigned variant = index%17-5;
    float high = variant>=8 ? .7f : 1.f;
    float low = variant>=4 && variant<8 ? .6f : 0.f;
    switch (variant%4) {
    case 0: return _mm_setr_ps(low,high,low,opacity);
    case 1: return _mm_setr_ps(low,high,high,opacity);
    case 2: return _mm_setr_ps(high,low,high,opacity);
    default: return _mm_setr_ps(high,high,low,opacity);
    }
}
