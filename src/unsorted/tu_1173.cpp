// TU 1173 (0xa4b120..0xa4b3d9, 12 functions).  Reconstructed by recon-io.
// No source-path string; placed by link order between TU 1172 (JSON parser) and
// prefetch.cpp (TU 1174), inside the ndlib/io group.  File name UNRESOLVED.
//
// What it is: a compiled-out (final build) tools / development connection.
// * Seven empty functions.  One of them, sub_0a4b350, is called from 9 places
//   with (&g_1754370, text, channel-or-NULL), e.g. 'cmdfromgametotools' after a
//   sprintf, so g_1754370 (the first .bss object after TU 1171's s_dirBuffer,
//   0x84 bytes up to the registrars below) is INFERRED to be this TU's
//   connection object and sub_0a4b350 a "send to tools" method with an empty
//   body.  The other six have no callers or references.
// * Two console commands registered by the static initialiser through
//   sub_09ada40 (table 0x16fe960): 'reloadPak' and 'reloadEffect', both with
//   empty handlers (DB names $cmd::reloadPak / $cmd::reloadEffect, string-evidence
//   from the registration table, assigned by the lead).
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-io.h"

// @func 0x00a4b120 sym=_ZL11sub_0a4b120PcmPKcz
// @func 0x00a4b1e0 sym=_ZL11sub_0a4b1e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a4b120, sub_0a4b1e0)

// INFERRED: object type and size (0x84 bytes of .bss before 0x17543f4);
// struct Unk_1754370 is declared in unk/ndlib-io.h Section B.
Unk_1754370 g_1754370;

// @func 0x00a4b300
// No callers.  INFERRED: signature.
void sub_0a4b300(void)
{
}

// @func 0x00a4b310
// No callers.  INFERRED: signature.
void sub_0a4b310(void)
{
}

// @func 0x00a4b320
// No callers.  INFERRED: signature.
void sub_0a4b320(void)
{
}

// @func 0x00a4b330
// No callers.  INFERRED: signature.
void sub_0a4b330(void)
{
}

// @func 0x00a4b340
// No callers.  INFERRED: signature.
void sub_0a4b340(void)
{
}

// @func 0x00a4b350
// Called as (&g_1754370, text, "cmdfromgametotools" or NULL).  Empty body.
// INFERRED: member of the g_1754370 object; parameter types from the call sites.
void Unk_1754370::sub_0a4b350(const char *text, const char *channel)
{
    (void)text;
    (void)channel;
}

// @func 0x00a4b360
// No callers.  INFERRED: signature.
void sub_0a4b360(void)
{
}

// @func 0x00a4b370
// $cmd::reloadPak: empty console command handler.  INFERRED: signature.
void sub_0a4b370(void)
{
}

// @func 0x00a4b380
// $cmd::reloadEffect: empty console command handler.  INFERRED: signature.
void sub_0a4b380(void)
{
}

// Registrar objects (one byte each at 0x17543f4 / 0x17543f5); the constructor is
// inlined into the static initialiser.  INFERRED: a registrar class whose
// address is passed as the (unused) first argument of sub_09ada40.
struct Unk_CmdRegistrar_a4b390 {
    Unk_CmdRegistrar_a4b390(const char *name, Unk_CmdHandler handler)
    {
        sub_09ada40(this, name, handler, NULL, true);
    }
};

// @func 0x00a4b390 sym=_GLOBAL__sub_I_tu_1173.cpp
// (static initialiser: registers 'reloadPak' then 'reloadEffect', handler
// argument 0, flag 1.)
static Unk_CmdRegistrar_a4b390 g_17543f4("reloadPak", sub_0a4b370);
static Unk_CmdRegistrar_a4b390 g_17543f5("reloadEffect", sub_0a4b380);
