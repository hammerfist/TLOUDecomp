#pragma once
#include <stdint.h>

// TU 380, 0x317ea0. [I] Shared callback ABI from the menu host.
// The network mail and helper callbacks ignore the event argument.
using Unk_ControlClickedFn = void (*)(const int32_t*);
void AddControlClickedHandler(void* host, uint32_t id, Unk_ControlClickedFn fn, void* user);
