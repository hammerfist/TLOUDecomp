// TU 851, 0x838140 to 0x83965c, 47 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-851.h"

using Node = Unk_TaskNode;
using Link = Unk_TaskNodeLink;
using Handle = Unk_ProcessHandle;
using State = Unk_ProcessStateObj;
using Record = Unk_StateRecord;

template<class T> static T& at(void* p, int n)
{
    return *(T*)((U8*)p + n);
}

template<class T = void> static T* service(int offset)
{
    return at<T*>(&g_1524a70, offset);
}

template<class R = void, class... A> static R invoke(void* p, int slot, A... args)
{
    return at<R(*)(void*, A...)>(*(void**)p, slot)(p, args...);
}

static Node*& node(Process* p) { return at<Node*>(p, 0xc8); }
static Handle handle(Process* p)
{
    return p ? Handle{p->m_pHandle, p->field_8c} : Handle{};
}

static void notify(U32 id)
{
    Unk_BoxedValue a = {}, b = {}, c = {}, d = {};
    sub_0777390(&g_1642b90, id, &a, &b, &c, &d);
}

static Unk_Thread g_164aaa0;
static volatile bool g_164aab0;

// @func 0x00838140
void* sub_0838140(void*, void* storage)
{
    if (!storage)
        storage = ::operator new(0x100);
    Process* p = new (storage) Process;
    *(U8**)p = g_14e40c0 + 16;
    at<U32>(p, 0xdc) = 0;
    return p;
}

// @func 0x00838190
I32 sub_0838190(Process* p, void* info)
{
    I32 result = p->Process::vf_60((Unk_ProcessSpawnInfo*)info);
    if (result > 0)
        return result;
    p->field_b0 = (Clock*)(service<U8>(0x18) + 0x90);
    Node* n = node(p) = at<Node*>(info, 0x28);
    at<U32>(p, 0xd0) = *(U32*)n->m_pDef->m_pGraph;
    at<U32>(p, 0xd4) = n->m_pDef->m_id;
    at<U32>(p, 0xd8) = n->m_kind;
    at<U32>(p, 0xdc) = 0xc0000000;
    at<bool>(p, 0xe1) = at<bool>(p, 0xe2) = false;
    at<float>(p, 0xe4) = at<float>(p, 0xe8) = 3.f;
    notify(0x2bebc809);
    Process* player = invoke<Process*>(service(0), 0x60, 0);
    Link* link = sub_08360e0(node(p));
    if (link && (link->field_3c & 6)) {
        Handle h = handle(player);
        Unk_BoxedValue reply, a, b = {}, c = {}, d = {};
        sub_0becb20(Unk_AsBoxed(&a), handle(p));
        sub_0a71ca0(&reply, nullptr, 0, 0xff9959e6, h.m_pRec, h.m_id, &a, &b, &c, &d);
        g_164a9c8 = handle(p);
    }
    return 0;
}

// @func 0x008383b0
void sub_08383b0(void* p)
{
    ((Process*)p)->Process::~Process();
}

// @func 0x008383c0
void sub_08383c0(void* p)
{
    sub_08383b0(p);
    ::operator delete(p);
}

// @func 0x008383e0
void sub_08383e0(Process* p, Link*, Link*)
{
    at<bool>(p, 0xe0) = true;
}

// @func 0x008383f0
Link* sub_08383f0(Process*, Link* link)
{
    if (!link->field_00) {
        for (Node* n = sub_0834370(g_164a780); n; n = sub_0835930(g_164a780, n)) {
            Link* candidate = sub_08360e0(n);
            if (candidate && candidate->field_00)
                return candidate;
        }
    }
    return link;
}

static void startLink(Process* p, Link* link)
{
    Level* level = sub_079f680(service<Unk_LevelMgr>(0x48), node(p)->field_20);
    if (!level || sub_08f9a40(level))
        invoke(p, 0x1c8, link, sub_08383f0(p, link));
}

// @func 0x00838460
void sub_0838460(Process* p)
{
    sub_08442d0(service<Unk_NdMessageManager>(0x78));
    if (!g_164aab0) {
        g_164aab0 = true;
        Unk_ThreadAttr attr = {0x8000, 0x2bb, ~0u, 0, "Write CFG file"};
        g_164aaa0 = CreateThread(&attr, sub_08385d0, (void*)(uintptr_t)node(p)->m_id);
    }
    Link* link = sub_08360e0(node(p));
    if (link)
        startLink(p, link);
    ++node(p)->field_66;
}

// @func 0x008385d0
void* sub_08385d0(void* arg)
{
    g_164aab0 = true;
    sub_0831390(U32(uintptr_t(arg)));
    sub_0c82720(&g_164aaa0);
    g_164aab0 = false;
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x00838600
void sub_0838600(Process* p)
{
    if (g_1637a78) {
        alignas(16) float pos[4];
        if (invoke<Process*>(service(0), 0x60, 0)) {
            TaskView v = sub_074a020(0);
            float x = v.rot[0], y = v.rot[1], z = v.rot[2], w = v.rot[3];
            float dist = g_181a770[8];
            float focus[4] = {v.pos[0] + dist*2*(x*z + w*y), v.pos[1] + dist*2*(y*z - w*x),
                              v.pos[2] + dist*(1 - 2*(x*x + y*y)), v.pos[3]};
            at<void(*)(float*, void*, float*)>(*(void**)service(8), 0x18)(pos, service(8), focus);
        } else {
            sub_0835fd0(node(p), (Unk_Vec4*)pos);
        }
        alignas(16) U8 query[32];
        auto* registry = service<Unk_LoadRegistry>(0x40);
        sub_07a6650((Unk_WantLoadRec_7a6650*)query, U64(pos), U64(node(p)));
        sub_0793f50(registry, (Unk_LoadRegionQuery*)query);
    }
    sub_0838740(p);
}

// @func 0x00838740
void sub_0838740(Process* p)
{
    if (g_1526220 == 1.f)
        return;
    sub_08360e0(node(p));
    float seconds = p->vf_b0().m_value / 300.f;
    float phase = (seconds - .5f) / ((at<float>(node(p), 0x90) + .5f) - .5f);
    float amount = 1.f - (phase > 0.f ? (phase < 1.f ? phase : 1.f) : 0.f);
    if (at<bool>(service(0), 0x2e97))
        amount = amount < .9f ? 0.f : 1.f;
    if (!at<bool>(p, 0xe1) && amount < 1.f) {
        at<bool>(p, 0xe1) = true;
        notify(0xb731b8b5);
    }
    sub_0bc8260(150, handle(p), g_1520540 < 1.f, amount, __FLT_MAX__);
}

// @func 0x008388c0
void sub_08388c0(Process* p)
{
    Link* link = sub_08360e0(node(p));
    if (!link)
        return;
    if (link->field_3c & 6)
        invoke(p, 0x1a0);
    if (!at<bool>(p, 0xe0))
        startLink(p, link);
}
// Default hooks at +0x1b0 and +0x1c0 each contain only a ret.

// @func 0x008389d0
void sub_08389d0(Process*, U32) {}

// @func 0x008389e0
void sub_08389e0(Process* p) { ++node(p)->field_68; }

// @func 0x008389f0
void sub_08389f0(Process*) {}

// @func 0x00838a00
float sub_0838a00(Process* p) { return at<float>(p, 0xe4); }

// @func 0x00838a10
float sub_0838a10(Process* p) { return at<float>(p, 0xe8); }

// @func 0x00838a20
float sub_0838a20(Process*) { return 0.f; }

// @func 0x00838a30
float sub_0838a30(Process* p) { return invoke<float>(p, 0x1d0); }

static void setDelays(Process* p, Unk_Event* event)
{
    if (event->m_numParams == 2) {
        float a = at<float>(event, 0x28);
        if (a >= 0.f) at<float>(p, 0xe4) = a;
        float b = at<float>(event, 0x38);
        if (b >= 0.f) at<float>(p, 0xe8) = b;
    }
}

// @func 0x00838a40
void sub_0838a40(Process* p, Unk_Event* event)
{
    U32 id;
    switch (event->m_message) {
    case 0xb7600b1b: id = node(p)->m_pDef->m_id; break;
    case 0x9c75f0e8: id = node(p)->m_id; break;
    case 0xf075c4b4: id = node(p)->m_kind; break;
    case 0xc8887624: invoke(p, 0x50); return;
    case 0xfe72b710: setDelays(p, event); return;
    case 0x8bf1e45d: {
        U32 state = sub_0a7f240(p);
        if ((!state || state == 0xc82fa912) && (node(p)->m_pInfo->field_08 & 1)) {
            if (event->m_numParams > 0)
                at<bool>(p, 0xe2) = sub_0becf20(Unk_AsBoxed(event->m_params), true);
            invoke(p, 0x180);
        }
        return;
    }
    default: return;
    }
    at<U32>(event, 0x18) = id;
    event->m_response.m_type = 3;
}

// @func 0x00838b80
void sub_0838b80(Process* p, const char* text)
{
    sub_0c84610(6);
    sub_0c84a70(text);
    invoke(p, 0x190);
}

// @func 0x00838c00
void NdTaskManager::Active::OnEvent(Unk_Event* event)
{
    Process* p = m_pOwner;
    if (event->m_message == 0x17ee2ac8) {
        setDelays(p, event);
        invoke(p, 0x180);
    } else if (event->m_message == 0x2061c32f) {
        if (!g_164a910)
            sub_0834a60(g_164a780, node(p));
        invoke(p, 0x188);
    } else {
        invoke(p, 0x78, event);
    }
}

// @func 0x00838cb0
void NdTaskManager::Active::Enter()
{
    Process* p = m_pOwner;
    Handle old = g_164a9e8;
    g_164a9e8 = handle(p);
    at<bool>(p, 0xe2) = false;
    sub_0a7ddc0(p);
    invoke(p, 0x198);
    g_164a9e8 = old;
}

// @func 0x00838d20
void NdTaskManager::Active::Update()
{
    Process* p = m_pOwner;
    g_164a9e8 = handle(p);
    invoke(p, 0x1a8);
    Node* n = node(p);
    bool show = false;
    if (n && n->m_pInfo) {
        auto* info = n->m_pInfo;
        if (info->m_kind == 0xa2e14f34)
            show = at<U32>(info, 0x20) != 0;
        else if (info->m_kind == 0x195341cf && info->field_0c) {
            show = sub_0bc4d50(info->field_0c, at<U32>(service(0), 0x2f94), nullptr) != nullptr;
            n = node(p);
        }
    }
    Link* link = sub_08360e0(n);
    if ((!g_164aa00 && (show || (link && (link->field_3c & 6)))) || at<bool>(service(0x10), 0x32)) {
        char label[128], time[64];
        n = node(p);
        sub_01316e0(label, "'%s-%s' is %s!\n", *(const char**)n->m_pDef, *(const char**)n, sub_0a7f210(p));
        I32 seconds = I32(at<I32>(service(0x18), 0xa0) / 300.f);
        sub_0007af0(time, "%02i:%02i:%02i", seconds / 3600, seconds / 60 % 60, seconds % 60);
    }
    if (Process* target = sub_0a7a3d0(&g_1769bb0, g_164aa04)) {
        SsInstance* ss = sub_0764c10(target);
        if (ss && at<U32>(ss, 0x24)) {
            sub_0764980(ss, g_164aa08, false);
            g_164aa04 = 0;
        }
    }
    g_164a9e8 = {};
}

// @func 0x00838f50
void NdTaskManager::Active::Exit()
{
    Process* p = m_pOwner;
    U32 reason = 0xd8b09e0c;
    if (sub_0a7f1e0(p, 0x7f11910e) || node(p)->m_state == 4) {
        invoke(p, 0x1c0);
        reason = 0x2061c32f;
    }
    invoke(p, 0x1b0, reason);
}

// @func 0x00838ff0
void NdTaskManager::Fail::Enter()
{
    invoke(m_pOwner, 0x1b8);
    sub_0835a80(g_164a780, true, m_pOwner);
}

// @func 0x00839030
void NdTaskManager::Fail::Exit()
{
    at<float>(m_pOwner, 0xe4) = at<float>(m_pOwner, 0xe8) = 3.f;
}

// @func 0x00839050
void NdTaskManager::Fail::OnEvent(Unk_Event* event)
{
    Process* p = m_pOwner;
    float amount = sub_0bc8b20(0);
    if (event->m_message != 0x17ee2ac8)
        invoke(p, 0x78, event);
    else if (!(amount > 0.f))
        setDelays(p, event);
}

static bool reached(Process* p, float seconds)
{
    I32 ticks = I32(seconds * 300.f);
    return sub_0a7ddf0(p, &ticks);
}

// @func 0x008390d0
void NdTaskManager::Fail::Update()
{
    Process* p = m_pOwner;
    float elapsed = float(p->vf_b0().m_value);
    float start = invoke<float>(m_pOwner, 0x1d0);
    float other = invoke<float>(m_pOwner, 0x1e0);
    float half = invoke<float>(p, 0x1d8) * .5f;
    MusicMode(service<NdMusicManager>(0x90), 1);
    if (reached(p, start) || reached(p, other)) {
        float fade = start < elapsed / 300.f ? 1.f : 0.f;
        sub_0bc8260(151, handle(p), 1, fade, fade);
        U8 on = 1, off = 0;
        sub_0bcb980(&g_1520750, &on);
        I32 duration = 30;
        sub_0bca420(0xfc789397, &g_1520750, &off, 100, &duration, 1.f);
    }
    float a = start + invoke<float>(p, 0x1d8) + .5f;
    float b = other + half + .25f;
    if (reached(p, a > b ? a : b)) {
        I32 ticks = 84;
        sub_0bc8410(0, 151, &ticks, 1, 1.f);
        if (Node* next = sub_0835960(g_164a780, false)) {
            g_164a9f8 = next;
            sub_0834a10(g_164a780, next);
            sub_0a7f5a0(m_pOwner);
        } else {
            sub_0a7f2f0(m_pOwner, "Task %s Error!\n", *(const char**)node(p));
        }
    }
}

// @func 0x00839340
void NdTaskManager::Complete::Update()
{
    if (!g_164a910)
        sub_0834a60(g_164a780, node(m_pOwner));
}

// @func 0x008393b0
void NdTaskManager::ErrorState::Update()
{
    char message[128];
    snprintf(message, sizeof(message), "Task %s Error!\n", *(const char**)node(m_pOwner));
}

// @func 0x00838bc0
State* sub_0838bc0(const Record* r, void*)
{
    auto* s = new NdTaskManager::Active;
    s->m_pRecord = r;
    return s;
}

// @func 0x00838bf0
bool sub_0838bf0(Process* p)
{
    return sub_0a802a0(p, &g_164aab8);
}

// @func 0x008393f0 sym=_ZN13NdTaskManager6ActiveD2Ev


// @func 0x00839400 sym=_ZN13NdTaskManager6ActiveD0Ev
NdTaskManager::Active::~Active() {}

// @func 0x00838fb0
State* sub_0838fb0(const Record* r, void*)
{
    auto* s = new NdTaskManager::Fail;
    s->m_pRecord = r;
    return s;
}

// @func 0x00838fe0
bool sub_0838fe0(Process* p)
{
    return sub_0a802a0(p, &g_164aad8);
}

// @func 0x00839420 sym=_ZN13NdTaskManager4FailD2Ev


// @func 0x00839430 sym=_ZN13NdTaskManager4FailD0Ev
NdTaskManager::Fail::~Fail() {}

// @func 0x00839300
State* sub_0839300(const Record* r, void*)
{
    auto* s = new NdTaskManager::Complete;
    s->m_pRecord = r;
    return s;
}

// @func 0x00839330
bool sub_0839330(Process* p)
{
    return sub_0a802a0(p, &g_164aaf8);
}

// @func 0x00839450 sym=_ZN13NdTaskManager8CompleteD2Ev


// @func 0x00839460 sym=_ZN13NdTaskManager8CompleteD0Ev
NdTaskManager::Complete::~Complete() {}

// @func 0x00839370
State* sub_0839370(const Record* r, void*)
{
    auto* s = new NdTaskManager::ErrorState;
    s->m_pRecord = r;
    return s;
}

// @func 0x008393a0
bool sub_08393a0(Process* p)
{
    return sub_0a802a0(p, &g_164ab18);
}

// @func 0x00839480 sym=_ZN13NdTaskManager10ErrorStateD2Ev


// @func 0x00839490 sym=_ZN13NdTaskManager10ErrorStateD0Ev
NdTaskManager::ErrorState::~ErrorState() {}

// @func 0x008394b0
void sub_08394b0()
{
    g_164a9c8.m_pRec = nullptr;
    g_164a9c8.m_id = 0;
    g_164a9d8.m_pRec = nullptr;
    g_164a9d8.m_id = 0;
    g_164a9e8.m_pRec = nullptr;
    g_164a9e8.m_id = 0;
    g_164aa04 = g_164aa08 = 0;
    const char* name = "NdTaskManager";
    U32 id = StringToStringId(name, true);
    sub_0beb8e0(&g_164aa10, (void*)name, id, sub_0838140, 0x10000, StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_164aa10, g_1520448);
    g_164aaa0 = {};
    sub_001b9a0(&g_164aab8, name, "Active", sub_0838bc0, StringToStringId("Active", true), 6);
    sub_001b9a0(&g_164aad8, name, "Fail", sub_0838fb0, StringToStringId("Fail", true), 0);
    sub_001b9a0(&g_164aaf8, name, "Complete", sub_0839300, StringToStringId("Complete", true), 6);
    sub_001b9a0(&g_164ab18, name, "ErrorState", sub_0839370, StringToStringId("ErrorState", true), 0);
}
