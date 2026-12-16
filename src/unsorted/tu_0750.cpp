// TU 750, 0x759240 to 0x759bde, 19 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-750.h"

using SV = Unk_ScriptValue;
using Controller = NdCutsceneController;

static Controller* ActiveController()
{
    return (Controller*)sub_0755490(false);
}

static Controller* NextController(ScriptArgIterator& it)
{
    return (Controller*)sub_0755730(it.sub_0812670(g_1520710, g_1520714));
}

static U32 CurrentId(Controller* c)
{
    Process* p = c ? c->sub_0755d30() : nullptr;
    return p ? sub_0956d00(p) : 0;
}

static float CurrentFrame(Controller* c)
{
    Process* p = c ? c->sub_0755d30() : nullptr;
    if (!p)
        return -1.f;
    float* clock = *(float**)((U8*)p + 0x128);
    return clock[4];
}

// Q14: a separate helper rather than a flag on CurrentFrame; with a shared body the common
// clock[4] load is hoisted ahead of clock[3], the original loads clock[3] first.
static float CurrentMayaFrame(Controller* c)
{
    Process* p = c ? c->sub_0755d30() : nullptr;
    if (!p)
        return -1.f;
    float* clock = *(float**)((U8*)p + 0x128);
    return clock[3] + clock[4];
}

// @func 0x00759240
SV sub_0759240(int, SV*, const void*)
{
    Controller* c = ActiveController();
    return Unk_SV(c ? c->field_a8 : 0);
}

// @func 0x00759270
SV sub_0759270(int, SV*, const void*)
{
    Controller* c = ActiveController();
    return Unk_SV(c ? c->m_sequenceId : 0);
}

// @func 0x007592a0
SV sub_07592a0(int, SV*, const void*)
{
    Controller* c = ActiveController();
    return Unk_SV(CurrentId(c));
}

// @func 0x007592e0
SV sub_07592e0(int, SV*, const void*)
{
    Controller* c = ActiveController();
    return Unk_SV(c ? c->m_current : -1);
}

// @func 0x00759310
float sub_0759310()
{
    return CurrentFrame(ActiveController());
}

// @func 0x00759350
SV sub_0759350(int, SV*, const void*)
{
    Controller* c = ActiveController();
    return Unk_SVFloat(CurrentFrame(c));
}

// @func 0x00759390
SV sub_0759390(int, SV*, const void*)
{
    Controller* c = ActiveController();
    return Unk_SVFloat(CurrentMayaFrame(c));
}

// @func 0x007593e0
SV sub_07593e0(int, SV*, const void*)
{
    Controller* c = ActiveController();
    if (c)
        c->sub_07585b0();
    return Unk_SV(0);
}

// @func 0x00759400
SV sub_0759400(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Controller* c = NextController(it);
    return Unk_SV(c ? c->m_sequenceId : 0);
}

// @func 0x00759470
SV sub_0759470(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Controller* c = NextController(it);
    return Unk_SVFloat(c ? float(c->m_totalFrames) : -1.f);
}

// @func 0x007594f0
SV sub_07594f0(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Controller* c = NextController(it);
    return Unk_SVFloat(c ? c->sub_0755f10() : -1.f);
}

// @func 0x00759570
SV sub_0759570(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Controller* c = NextController(it);
    return Unk_SVFloat(c ? c->sub_0756000() : -1.f);
}

// @func 0x007595f0
SV sub_07595f0(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Controller* c = NextController(it);
    return Unk_SV(c && c->m_mode == 2);
}

// @func 0x00759670
SV sub_0759670(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Controller* c = NextController(it);
    return Unk_SV(CurrentId(c));
}

// @func 0x007596f0
SV sub_07596f0(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Controller* c = NextController(it);
    return Unk_SVFloat(CurrentFrame(c));
}

// @func 0x00759780
SV sub_0759780(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Controller* c = NextController(it);
    return Unk_SVFloat(CurrentMayaFrame(c));
}

// @func 0x00759820
SV sub_0759820(int argc, SV* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    Controller* c = NextController(it);
    float a = it.NextFloat(0.f, g_1520714);
    float b = it.NextFloat(0.f, g_1520714);
    float end = it.NextFloat(-1.f, g_1520714);
    if (c)
        c->sub_0756040(a, b, end);
    return Unk_SV(0);
}

// @func 0x007598e0
void sub_07598e0()
{
    // Empty in the executable.
}

static Unk_ScriptNativeRecord g_163a4c8;
static Unk_ScriptNativeRecord g_163a4e0;
static Unk_ScriptNativeRecord g_163a4f8;
static Unk_ScriptNativeRecord g_163a510;
static Unk_ScriptNativeRecord g_163a528;
static Unk_ScriptNativeRecord g_163a540;
static Unk_ScriptNativeRecord g_163a558;
static Unk_ScriptNativeRecord g_163a570;
static Unk_ScriptNativeRecord g_163a588;
static Unk_ScriptNativeRecord g_163a5a0;
static Unk_ScriptNativeRecord g_163a5b8;
static Unk_ScriptNativeRecord g_163a5d0;
static Unk_ScriptNativeRecord g_163a5e8;
static Unk_ScriptNativeRecord g_163a600;
static Unk_ScriptNativeRecord g_163a618;
static Unk_ScriptNativeRecord g_163a630;

// @func 0x007598f0
void sub_07598f0()
{
    RECON_REGISTER_NATIVE(g_163a4c8, "cutscene-get-active-controller", sub_0759240);
    RECON_REGISTER_NATIVE(g_163a4e0, "cutscene-get-active-sequence", sub_0759270);
    RECON_REGISTER_NATIVE(g_163a4f8, "cutscene-get-active", sub_07592a0);
    RECON_REGISTER_NATIVE(g_163a510, "cutscene-get-active-index", sub_07592e0);
    RECON_REGISTER_NATIVE(g_163a528, "cutscene-get-active-frame", sub_0759350);
    RECON_REGISTER_NATIVE(g_163a540, "cutscene-get-active-maya-frame", sub_0759390);
    RECON_REGISTER_NATIVE(g_163a558, "cutscene-skip-active-sequence", sub_07593e0);
    RECON_REGISTER_NATIVE(g_163a570, "cutscene-controller-get-sequence", sub_0759400);
    RECON_REGISTER_NATIVE(g_163a588, "cutscene-controller-get-num-frames", sub_0759470);
    RECON_REGISTER_NATIVE(g_163a5a0, "cutscene-controller-get-current-frame", sub_07594f0);
    RECON_REGISTER_NATIVE(g_163a5b8, "cutscene-controller-get-overall-phase", sub_0759570);
    RECON_REGISTER_NATIVE(g_163a5d0, "cutscene-controller-playing?", sub_07595f0);
    RECON_REGISTER_NATIVE(g_163a5e8, "cutscene-controller-get-current-cutscene", sub_0759670);
    RECON_REGISTER_NATIVE(g_163a600, "cutscene-controller-get-current-cutscene-frame", sub_07596f0);
    RECON_REGISTER_NATIVE(g_163a618, "cutscene-controller-get-current-cutscene-maya-frame", sub_0759780);
    RECON_REGISTER_NATIVE(g_163a630, "cutscene-controller-set-camera-timing", sub_0759820);
}
