// TU 895, 0x898520..0x898582, 3 functions. No source path string.
// Between path-waypoints.cpp and nav-mesh-handle.cpp. Action pack handles.
#include "unk/nav.h"
#include "unk/gamelib-script.h"

// @func 0x00898520
void sub_0898520(void* handle, const void* pack)
{
    auto& id = *(uint32_t*)handle;
    id = 0xffffffff;
    if (pack)
        id = *(const uint32_t*)((const uint8_t*)pack + 0xc);
}

// @func 0x00898540
void* sub_0898540(void* handle)
{
    uint32_t id = *(uint32_t*)handle;
    return id == 0xffffffff ? NULL : sub_0896250(&g_167b580, id);
}

// @func 0x00898560
bool sub_0898560(const void* handle)
{
    uint32_t id = *(const uint32_t*)handle;
    return id != 0xffffffff && !sub_0896250(&g_167b580, id);
}
