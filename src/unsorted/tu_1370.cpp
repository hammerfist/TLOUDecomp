// TU 1370 (0xbb9790..0xbb9c48). No source path string; placed by link order just
// before ndlib/script/script-material-param.cpp (tu_modules.csv: ndlib/script, low).
//
// Content: the per-object header helpers, eleven Scaleform script natives that are
// compiled-out stubs in this build, two empty functions, and the static
// initialiser that registers the natives.  Native names come from the
// registration strings (`$script::...` in the database); the C++ identifiers here
// are placeholders because the originals are not known.

#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/script.h"

// @func 0x00bb9790 sym=_ZL11sub_0bb9790PcmPKcz
// @func 0x00bb9850 sym=_ZL11sub_0bb9850PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bb9790, sub_0bb9850)

// $script::scaleform-start-movie-internal
// @func 0x00bb9970
Unk_ScriptValue sub_0bb9970(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 1;
    return r;
}

// $script::scaleform-stop-movie-internal
// @func 0x00bb9980
Unk_ScriptValue sub_0bb9980(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 1;
    return r;
}

// $script::scaleform-set-viewport
// @func 0x00bb9990
Unk_ScriptValue sub_0bb9990(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 1;
    return r;
}

// $script::scaleform-set-viewport-pct
// @func 0x00bb99a0
Unk_ScriptValue sub_0bb99a0(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 1;
    return r;
}

// $script::scaleform-invoke
// @func 0x00bb99b0
Unk_ScriptValue sub_0bb99b0(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 1;
    return r;
}

// $script::scaleform-get-boolean
// @func 0x00bb99c0
Unk_ScriptValue sub_0bb99c0(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 0;
    return r;
}

// $script::scaleform-set-boolean
// @func 0x00bb99d0
Unk_ScriptValue sub_0bb99d0(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 0;
    return r;
}

// $script::scaleform-get-int32
// @func 0x00bb99e0
Unk_ScriptValue sub_0bb99e0(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 0;
    return r;
}

// $script::scaleform-set-int32
// @func 0x00bb99f0
Unk_ScriptValue sub_0bb99f0(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 0;
    return r;
}

// $script::scaleform-get-float
// @func 0x00bb9a00
Unk_ScriptValue sub_0bb9a00(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 0;
    return r;
}

// $script::scaleform-set-float
// @func 0x00bb9a10
Unk_ScriptValue sub_0bb9a10(int, Unk_ScriptValue *, const void *)
{
    Unk_ScriptValue r;
    r.m_i64 = 0;
    return r;
}

// @func 0x00bb9a20
// Empty; no callers, no pointer.  UNRESOLVED: signature.
void sub_0bb9a20(void)
{
}

// @func 0x00bb9a30
// Empty; one caller (sub_09b2e10).  UNRESOLVED: signature.
void sub_0bb9a30(void)
{
}

// Registration records (bss 0x1a7c500 + 0x18*i).
extern Unk_ScriptNativeRecord g_1a7c500, g_1a7c518, g_1a7c530, g_1a7c548, g_1a7c560,
    g_1a7c578, g_1a7c590, g_1a7c5a8, g_1a7c5c0, g_1a7c5d8, g_1a7c5f0;

// INFERRED: a registration macro expands to `fn` in a stack slot, the name
// hashed, then the record constructor; one per native, in source order.
#define RECON_REGISTER_NATIVE(rec, name, func)                   \
    do {                                                          \
        Unk_ScriptNativeFn fn_ = (func);                          \
        sub_0bc3b70(&(rec), &fn_, StringToStringId((name), true)); \
    } while (0)

// @func 0x00bb9a40
// Static initialiser (.ctors slot 0x1555568).
void sub_0bb9a40(void)
{
    RECON_REGISTER_NATIVE(g_1a7c500, "scaleform-start-movie-internal", sub_0bb9970);
    RECON_REGISTER_NATIVE(g_1a7c518, "scaleform-stop-movie-internal", sub_0bb9980);
    RECON_REGISTER_NATIVE(g_1a7c530, "scaleform-set-viewport", sub_0bb9990);
    RECON_REGISTER_NATIVE(g_1a7c548, "scaleform-set-viewport-pct", sub_0bb99a0);
    RECON_REGISTER_NATIVE(g_1a7c560, "scaleform-invoke", sub_0bb99b0);
    RECON_REGISTER_NATIVE(g_1a7c578, "scaleform-get-boolean", sub_0bb99c0);
    RECON_REGISTER_NATIVE(g_1a7c590, "scaleform-set-boolean", sub_0bb99d0);
    RECON_REGISTER_NATIVE(g_1a7c5a8, "scaleform-get-int32", sub_0bb99e0);
    RECON_REGISTER_NATIVE(g_1a7c5c0, "scaleform-set-int32", sub_0bb99f0);
    RECON_REGISTER_NATIVE(g_1a7c5d8, "scaleform-get-float", sub_0bb9a00);
    RECON_REGISTER_NATIVE(g_1a7c5f0, "scaleform-set-float", sub_0bb9a10);
}
