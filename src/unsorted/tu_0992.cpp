// TU 992, 0x96d7f0 to 0x96dca4, 10 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-992.h"

template<class T> static T& at(void* p, int off) { return *(T*)((U8*)p + off); }
static Unk_0bf7400*& plot(Process* p) { return at<Unk_0bf7400*>(p, 0x148); }

// A single return in this build.

// @func 0x0096d7f0
void sub_096d7f0() {}

// @func 0x0096d800
static void* sub_096d800(void*, void* storage)
{
    if (!storage)
        storage = ::operator new(0x1a0);
    Process* p = new (storage) Process;
    *(U8**)p = g_14e9310 + 16;
    plot(p) = nullptr;
    float* rgba = &at<float>(p, 0x160);
    rgba[0] = rgba[1] = rgba[2] = 0.f;
    rgba[3] = 1.f;
    at<char>(p, 0xc8) = 0;
    return p;
}

// @func 0x0096d860
static Unk_ScriptValue sub_096d860(int, Unk_ScriptValue*, const void*) { return Unk_SV(0); }

// @func 0x0096d870
void sub_096d870(Process* p)
{
    *(U8**)p = g_14e9310 + 16;
    if (auto* object = plot(p)) {
        sub_0bf7570(object);
        ::operator delete(object);
    }
    p->Process::~Process();
}

// @func 0x0096d8b0
void sub_096d8b0(Process* p)
{
    sub_096d870(p);
    ::operator delete(p);
}

// @func 0x0096d900
void sub_096d900(Process* p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    p->Process::vf_10(delta, lo, hi);
    if (plot(p)) {
        sub_0bf7510(plot(p), delta, lo, hi);
        uintptr_t addr = uintptr_t(plot(p));
        if (addr && addr >= lo && addr < hi)
            plot(p) = (Unk_0bf7400*)(addr + delta);
    }
}

// @func 0x0096d960
I32 sub_096d960(Process* p, Unk_ProcessSpawnInfo* spawn)
{
    I32 result = p->Process::vf_60(spawn);
    if (result > 0)
        return result;
    auto* cfg = at<PlotSetup*>(spawn, 0x28);
    strncpy((char*)p + 0xc8, cfg->label, 128);
    at<char>(p, 0x147) = 0;
    auto* object = (Unk_0bf7400*)::operator new(0x5a0);
    Unk_0bf7400_Desc desc = {};
    if (cfg->type == 0x49dd7056)
        desc.bytes[0] = 1;
    else if (cfg->type != 0x14455511)
        sub_0c84e70(3, "plot: given invalid graph type '%s'\n", "");
    memset(desc.bytes + 4, 1, 4);
    desc.bytes[9] = desc.bytes[10] = !cfg->fixed;
    for (int c = 0; c < 4; ++c) {
        float v = cfg->rgba[c];
        desc.bytes[12 + c] = U8((v > 0.f ? (v < 1.f ? v : 1.f) : 0.f) * 255.f);
    }
    desc.bytes[16] = cfg->flag;
    desc.bytes[17] = 1;
    for (int j = 0; j < 2; ++j) {
        at<float>(&desc, 20 + j * 4) = cfg->range[j];
        at<float>(&desc, 28 + j * 4) = !cfg->fixed && cfg->scale[j] > 0.f ? cfg->scale[j] : -1.f;
    }
    sub_0bf7400(object, cfg->label, cfg->count, &desc, cfg->x, cfg->y, cfg->width, cfg->height);
    plot(p) = object;
    memcpy((U8*)p + 0x150, (U8*)cfg + 0x18, 0x34);
    at<U32>(p, 0x184) = 0;
    return 0;
}

// @func 0x0096dbc0
U32 sub_096dbc0(Process*) { return 0; }

// @func 0x0096dbd0
void sub_096dbd0(Process* p)
{
    if (I32(at<U32>(p->field_b0, 0x10) - plot(p)->frame) > 1500)
        sub_0a7f5a0(p);
}

static Unk_TypeRecord g_16e4268;
static Unk_ScriptNativeRecord g_16e42f8;

// @func 0x0096dc00
void sub_096dc00()
{
    const char* name = "QuickPlotProcess";
    U32 id = StringToStringId(name, true);
    sub_0beb8e0(&g_16e4268, (void*)name, id, sub_096d800, 0x800, StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16e4268, g_1520448);
    RECON_REGISTER_NATIVE(g_16e42f8, "plot-internal", sub_096d860);
}
