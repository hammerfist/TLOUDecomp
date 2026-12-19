// t1ps4/src/game/player/player-inventory.cpp (TU 464, 0x459950..0x4678d5, 161 functions).
// Companion to the 129 functions in upstream player-inventory.cpp. Path evidence:
// EventHandler assertion at 0x466f40. State and action classes follow upstream declarations.
#include "unk/player-inventory-extra.h"

void* operator new(size_t);
inline void* operator new(size_t, void* p) noexcept { return p; }
template<class T> static inline T& invAt(void* p, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}
static inline Unk_14b6400* invController(Process* owner)
{
    return invAt<Unk_14b6400*>(owner, 0x11c0);
}
template<class R> static inline R invCall(void* obj, size_t offset)
{
    return invAt<R(*)(void*)>(invAt<void*>(obj, 0), offset)(obj);
}

// @func 0x0045fa40
bool Unk_14b6400::vf_58()
{
    auto* a = sub_07f4f20(0, false);
    return !(a && a->m_id == 3) && m_state != 6;
}

// @func 0x004663e0 sym=_ZN24Unk_InventoryCloseActionD1Ev
// @func 0x004663f0 sym=_ZN24Unk_InventoryCloseActionD0Ev
Unk_InventoryCloseAction::~Unk_InventoryCloseAction() {}

// @func 0x00466400
void Unk_InventoryCloseAction::vf_10(void* owner)
{
    Unk_CommonAction::vf_10(owner);
    sub_0466660(static_cast<Character*>(owner), .2f);
}

// @func 0x00466430
void Unk_InventoryCloseAction::vf_18(void* owner)
{
    auto* player = static_cast<Character*>(owner);
    sub_0466870(player, true);
    auto* layer = sub_09fa100(sub_07dcc00(player), 0xc5483e85);
    if (layer) sub_09c6e90((AnimLayer*)layer, .2f, 1);
    U32 screen = invAt<U32>(owner, 0x27d4);
    invAt<U32>(invAt<void*>(g_15ff120 + size_t(screen) * 0x5f0, 0x568), 0x1180) = 0;
}

// @func 0x004664a0
void Unk_InventoryCloseAction::vf_28(void* owner)
{
    Unk_CommonAction::vf_28(owner);
    if ((m_state | 1) == 3) m_flags |= 2;
}

// @func 0x00466f10 sym=_ZN19Unk_PlayerInventoryD1Ev
// @func 0x00466f20 sym=_ZN19Unk_PlayerInventoryD0Ev
Unk_PlayerInventory::~Unk_PlayerInventory() {}

// @func 0x004670b0
void Unk_PlayerInventory::Enter()
{
    auto* p = static_cast<Character*>(m_pOwner);
    invController(p)->vf_40();
    // Q14: Pass the look-at point as a temporary for the frame constructor.
    m_lookAt = BoundFrame(GetDefaultCameraLookAtPoint(p), p->sub_07cdf80());
    m_80 = _mm_setzero_ps();
    m_90 = m_91 = false;
    if (invController(p)->vf_248() != 1)
        invCall<void>(invAt<void*>(p, 0x1088), 0x1b8);
}

// @func 0x00467170
void Unk_PlayerInventory::Exit()
{
    auto* p = m_pOwner;
    if (auto* controller = invController(p)) controller->vf_50();
    if (sub_0a7f2c0(p) == 0x25e31bdb && m_91) {
        void* mode = (U8*)p + 0x2528;
        sub_0473160(mode, true, false);
        sub_0472bc0(mode, true);
        sub_04724c0(mode, sub_0472860(mode));
    }
}

// @func 0x004671f0
void Unk_PlayerInventory::Update()
{
    auto* p = m_pOwner;
    sub_04672b0();
    invController(p)->vf_70();
    if (invCall<bool>(invAt<void*>(p, 0x1170), 0xf0))
        invCall<void>(p, 0xa90);
    else {
        invController(p)->vf_48();
        if (!invController(p)->vf_58()) invCall<void>(p, 0xac0);
    }
    sub_054ca70(this);
}

// @func 0x00467270
void Unk_PlayerInventory::vf_58()
{
    sub_07bec40(static_cast<Character*>(m_pOwner), 7);
    invAt<U16>(m_pOwner, 0x1018) = 1;
}

// @func 0x004672a0
bool Unk_PlayerInventory::vf_90() { return true; }

// @func 0x004672b0
void Unk_PlayerInventory::sub_04672b0()
{
    auto* player = static_cast<Character*>(m_pOwner);
    U32 state = sub_09cd890(sub_09fad80(sub_07dcc00(player)));
    __m128 target = GetDefaultCameraLookAtPoint(player).m;
    if (state == 0xa256bb87 || state == 0xfd8a8902 || state == 0x2ab1f677)
        target = player->m_boundFrame.GetLocatorWs().m_pos.m + _mm_setr_ps(0,1,0,1);
    __m128 delta = m_lookAt.GetLocatorWs().m_pos.m - target;
    float dt = GetProcessDeltaTime(), x = 10 * dt;
    __m128 decay = _mm_set1_ps(1 / (1 + x + x * (.48f * x) + x * (x * (.235f * x))));
    __m128 speed = _mm_set1_ps(10);
    __m128 step = (m_80.m + delta * speed) * _mm_set1_ps(dt);
    m_80 = (m_80.m - step * speed) * decay;
    m_lookAt.sub_0a7c000(target + (delta + step) * decay);
}

// @func 0x00467410
void Unk_InventoryObserver::vf_28(uint32_t key, Unk_ScriptObserverArg)
{
    if (key != 0xcb1b506f) return;
    for (int i = 0; i < 2; ++i)
        if (auto* player = GetPlayer(i)) invController(player)->vf_38(player, nullptr, nullptr);
    // Tail dispatch at 0x467478 supplies only the receiver.
    if (m_pChained) invCall<void>(m_pChained, 0x20);
}

// @func 0x00467490 sym=_ZN23Unk_PlayerInventoryFailD1Ev
// @func 0x004674a0 sym=_ZN23Unk_PlayerInventoryFailD0Ev
Unk_PlayerInventoryFail::~Unk_PlayerInventoryFail() {}

// @func 0x004674c0
void Unk_PlayerInventoryFail::Enter()
{
    auto* p = m_pOwner;
    invController(p)->sub_07f4e80(0, true);
    invController(p)->CreateAction(0);
    auto* controller = invController(p);
    void* action = ::operator new(sizeof(Unk_CommonAction));
    auto* update = (Unk_CommonUpdate*)::operator new(0x90);
    initPushUpdate(update, 0x2ea74949, nullptr, 2, .2f, .2f);
    controller->sub_07f4cd0(0, new (action) Unk_CommonAction(new Unk_14b92e0, nullptr, update));
}

// @func 0x004675b0
void Unk_PlayerInventoryFail::Update()
{
    invCall<void>(m_pOwner, 0xac0);
    sub_054ca70(this);
}

// @func 0x004669f0
void Unk_14b6400::sub_04669f0()
{
    if (m_200) return;
    auto* job = (Unk_CastJob*)m_castJob.m_job;
    sub_0936fc0(job, 1, 1, 0, 0, nullptr, 0);
    auto* player = (Character*)m_pOwner;
    Unk_Vec4 from = player->m_boundFrame.GetLocatorWs().m_pos.m + _mm_setr_ps(0,1,0,1);
    __m128 q = sub_074a020(invAt<I32>(player, 0x27d4)).m_rot.m;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    float yz = y*z - w*x;
    __m128 axis = _mm_setr_ps(x*z + w*y, yz, -(x*x + y*y), yz);
    Unk_Vec4 to = from.m - (axis + axis + _mm_setr_ps(0,0,1,0));
    sub_0937240(job, 0, &from, &to);
    Unk_ProcessHandle ignore = {};
    sub_09372e0(job, 0x10001a, 0, &ignore);
    sub_09370e0(job, "", 0, "", 1);
}

// @func 0x00466f40
void Unk_PlayerInventory::OnEvent(Unk_Event* event)
{
    if (event->m_message == 0x9e2c1d8f) {
        Unk_Vec4 pos = m_lookAt.GetLocatorWs().m_pos;
        __m128 mask = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
        int invalid = _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(pos.m, mask), mask));
        RECON_ASSERT(!(invalid & 7), "IsFinite(posWs)",
            "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-inventory.cpp",
            "EventHandler", 0x1104);
        Unk_AllocContext ctx = {11};
        auto* point = (Unk_Vec4*)sub_0c81190(16, &ctx);
        *point = pos;
        Unk_BoxedValue response;
        response.m_type = 10;
        sub_0becb40((void**)&response.m_value, point);
        event->m_response = response;
        return;
    }
    if (event->m_message != 0x539335e) {
        Unk_PlayerStateBase::OnEvent(event);
        return;
    }
    auto* p = m_pOwner;
    Unk_PlayerStateBase::OnEvent(event);
    if (sub_0a7de90(p)) {
        m_91 = invController(p)->vf_250();
        return;
    }
    auto* attack = sub_003dd90(event);
    if (attack && attack->m_kind == 2 && invAt<U32>(attack, 0x8f4) - 1 < 2) return;
    invCall<void>(p, 0xac0);
}

// @func 0x00466250
void Unk_14b6400::sub_0466250()
{
    sub_07f4e80(1, true);
    CreateAction(4);
    void* memory = ::operator new(sizeof(Unk_InventoryCloseAction));
    auto& h = invAt<Unk_ProcessHandle>(m_pOwner, 0xff8);
    Process* pack = Unk_ProcessFromHandle(h);
    bool flag = vf_78();
    auto* finish = new Unk_14b8ce8(0x60c5aae9, 0xc5483e85);
    // Construct with the finish condition already installed for ValidatePointers.
    // The private upstream default constructor would supply three null arguments.
    auto* base = new (memory) Unk_CommonAction(nullptr, finish, nullptr);
    invAt<void**>(memory, 0) = vt_014b6678 + 2;
    auto handle = Unk_NetHandleOf(pack);
    invAt<Unk_ProcessHandleRec*>(memory, 0x48) = handle.m_pRec;
    invAt<U32>(memory, 0x50) = handle.m_id;
    invAt<bool>(memory, 0x58) = flag;
    sub_07f4cd0(1, base);
}

// @func 0x004664d0
void Unk_InventoryCloseAction::vf_38(void* owner)
{
    Unk_CommonAction::vf_38(owner);
    auto* player = (Character*)owner;
    auto* layer = sub_09fa100(sub_07dcc00(player), 0xc5483e85);
    if (!layer || !sub_09fbd50(layer)) {
        m_state = 3;
        return;
    }
    float phase = sub_09fbd50(layer)->sub_09e2e50();
    float threshold = sub_049e590(player) ? .97f : .9f;
    float remaining = 1 - phase;
    if (sub_09fbd50(layer)->sub_09e2e50() > threshold)
        sub_0466870(player, false);
    if (remaining > 0) {
        sub_0c84610(2);
        sub_0c84640("invphase: %f\n", (double)remaining);
        U8* hud = g_15ff120 + invAt<U32>(player, 0x27d4) * 0x5f0;
        sub_0af4740(hud, 0x40);
        bool hide = invController(player)->vf_248() != 0;
        float t = (remaining - .6f) / .4f;
        invAt<float>(invAt<void*>(hud, 0x568), 0x1180) = hide || t < 0 ? 0 : t > 1 ? 1 : t;
    }
}

// @func 0x00466660
void Unk_InventoryCloseAction::sub_0466660(Character* player, float fade)
{
    void* anim = sub_07dcc00(player);
    auto* layer = (AnimLayer*)sub_09fa100(anim, 0xc5483e85);
    bool existing = layer != nullptr;
    if (existing) {
        sub_09c6ed0(layer);
        invAt<U8>(layer, 0x4e8) = 1;
        sub_09f5120(layer, 1, fade, 1);
    } else {
        layer = sub_09f9540(anim, 0xc5483e85, 1, 15);
        invAt<void*>(layer, 0x520) = g_1512c00;
        invAt<void*>(layer, 0x528) = g_1512c10;
    }
    Unk_AnimFadeParams params;
    params.m_a0 = 0;
    params.m_a4 = params.m_a8 = existing ? fade : 0;
    params.m_c8 = 1;
    params.m_hasApRef = params.m_c9_9 = 0;
    sub_09cd0d0((Unk_AnimStateLayer*)layer, 0x60c5aae9, &params);
    if (!existing) sub_09f5120(layer, 1, fade, 1);
}

// @func 0x00466870
void Unk_InventoryCloseAction::sub_0466870(Character* player, bool notify)
{
    auto* pack = Unk_ProcessFromHandle(m_pRec, m_pid);
    if (!pack) return;
    sub_0a7f5b0(pack);
    auto& props = invAt<void*>(player, 0xfe0);
    sub_07aaaf0(props, 2);
    invController(player)->vf_d8();
    if (!notify) return;
    int index = sub_07a96d0(props, 2);
    if (index < 0) return;
    auto target = Unk_NetHandleOf(sub_07a9990(props, index));
    // Q14: read the recipient before setting up four separate invalid arguments.
    // PushParam skips these, so only type and payload are initialized.
    auto* receiver = target.m_pRec;
    const U32 receiverId = target.m_id;
    Unk_BoxedValue param0, param1, param2, param3, reply;
    param0.m_type = 0;
    param0.m_value = 0;
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&reply, nullptr, 0, 0xc67dabf7, receiver, receiverId,
                &param0, &param1, &param2, &param3);
}

U32 g_15dfbf8;
Unk_ScriptPointer g_15dfc00;
// The image constructs this object in place without registering a destructor.
alignas(Unk_InventoryObserver) U8 observerStorage[sizeof(Unk_InventoryObserver)]
    __asm__("g_15dfc18") __attribute__((used));

// @func 0x004675e0
void sub_04675e0()
{
    g_15dfc00 = {nullptr, -1, 0x1d2671be, nullptr};
    g_15dfbf8 = 0;
    sub_002e8f0(&g_15dfc00);
    const char* name = "ProcessInventoryBackPack";
    U32 id = StringToStringId(name, true);
    sub_0beb8e0(&g_15dfc50, (void*)name, id, ProcessInventoryBackPack_Factory, 0x10000,
                StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15dfc50, g_1520448);
    sub_001b9a0(&g_15dfce0, name, "Active", ProcessInventoryBackPack::Active::StateFactory,
                StringToStringId("Active", true), 6);
    sub_001b9a0(&g_15dfd00, name, "Net", ProcessInventoryBackPack::Net::StateFactory,
                StringToStringId("Net", true), 5);
    sub_001b9a0(&g_15dfd20, "Player", "Inventory", Unk_PlayerInventory::StateFactory,
                StringToStringId("Inventory", true), 6);
    new (observerStorage) Unk_InventoryObserver;
    sub_001b9a0(&g_15dfd40, "Player", "InventoryFail", Unk_PlayerInventoryFail::StateFactory,
                StringToStringId("InventoryFail", true), 6);
}
static struct Unk_Init464 { Unk_Init464() { sub_04675e0(); } } s_init464;

// @func 0x00466b50
void Unk_14b6400::sub_0466b50(U32 index)
{
    const Unk_InvRecipe* recipe = vf_160(index);
    if (!recipe || !vf_120(recipe)) return;
    m_lastCraftId = recipe->m_id;
    Unk_BoxedValue item = {recipe->m_id, 0, 3};
    Unk_BoxedValue owner = {m_pOwner ? m_pOwner->field_a8 : 0, 0, 3};
    Unk_BoxedValue none[2] = {};
    sub_0777390(&g_1642b90, 0x5f13eace, &item, &owner, &none[0], &none[1]);
    m_434 = index;
    m_438.m_value = invAt<I32>(invAt<void*>(m_pOwner, 0xb0), 0x10);
    if (!vf_90(recipe, true)) return;
    for (U32 i = 0; i < recipe->m_pIngredients->m_count; ++i) {
        const auto& ingredient = recipe->m_pIngredients->m_pItems[i];
        vf_98(ingredient.m_id, ingredient.m_count);
    }
    sub_04f5070(g_15eed78, 1, 0x1c9bef45, recipe->m_id);
    sub_04f5690(g_15eed78, 0xe67cf1f4, m_pOwner, recipe->m_id, 0, 0);
    if (Unk_NetIsNetGame()) {
        sub_0438130(sub_03f4800(g_15d5d40, m_pOwner), nullptr, 0x30b0d190, 1);
        if (auto* tracker = sub_03f4800(g_15d5d40, m_pOwner)) sub_038a0e0(tracker);
    }
    FactEntry entries[16];
    FactDictionary facts;
    facts.m_entries = entries;
    facts.m_capacity = 16;
    facts.m_count = 0;
    Unk_BoxedValue result = {recipe->m_id, 0, 3};
    FactEntry entry(0x26f68f7f, result);
    sub_0007480(&facts, &entry);
    sub_0017270(g_1565d90, 0x932b6a8b, m_pOwner, &facts, &g_16207d0, nullptr);
    sub_0073280(&g_15198f8);
}

Unk_CommonMove* Unk_14b6400::NewMove() const
{
    __m128 d = m_apOffset.m;
    if (UnkV_SafeSqrt(UnkV_Dot3(d, d))[0] > 0) {
        auto* move = new Unk_14b9058;
        move->m_08 = move->m_09 = true;
        return move;
    }
    return new Unk_14b9018;
}

static void inventoryBackSound(Character* player)
{
    U64 mem[0x220 / 8];
    sub_0702e10((Unk_SfxSpawnInfo*)mem, 0x127d59ff, Unk_NetHandleOf(player), 0, 0x658ac43c, 3);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)mem, nullptr);
}

// @func 0x0045fa80
void Unk_14b6400::vf_60(bool back)
{
    if (sub_0068dd0(g_156abe0)) {
        sub_0068d20(g_156abe0);
        if (!m_508 && m_sel.m_10 != -1) m_sel.m_10 = -1;
    }
    m_4f2 = m_4f3 = false;
    if (m_sel.m_viewing) {
        m_sel.m_viewing = m_sel.m_0d = false;
        sub_031be40(g_158d680 + 16, nullptr, true, 0, -1, 0, 0, 0, 1);
        sub_031c020(g_158d680 + 16, 1);
        if (back && !m_sel.m_0e) {
            inventoryBackSound(m_pOwner);
            return;
        }
    }
    if (back && m_sel.m_entry != -1) {
        invAt<U32>(invAt<U8*>(g_15ffd00, 0x568), 0x1828 + I64(m_sel.m_entry) * 4) = 0;
        m_sel.m_entry = -1;
        if (!m_sel.m_0e) {
            inventoryBackSound(m_pOwner);
            return;
        }
    }
    if (back && (m_sel.m_viewing || m_sel.m_entry != -1)) return;

    SetState(3);
    Unk_BoxedValue none[4] = {};
    sub_0777390(&g_1642b90, 0xf9c0685b, &none[0], &none[1], &none[2], &none[3]);
    __m128 offset = _mm_setzero_ps() - m_apOffset.m;
    m_apFrame.sub_0a7c000(offset + m_apFrame.GetLocatorWs().m_pos.m);
    sub_07f4e80(0, true);
    CreateAction(3);
    auto* move = NewMove();
    void* memory = ::operator new(sizeof(Unk_CommonAction));
    auto* update = new Unk_14b8da8(0x7e31f0d9, &m_apFrame, .2f, .2f, 0, false, false);
    auto* finish = new Unk_14b8ce8(0x7e31f0d9);
    sub_07f4cd0(0, new (memory) Unk_CommonAction(move, finish, update));
    sub_0466250();

    auto& h = invAt<Unk_ProcessHandle>(m_pOwner, 0xff8);
    auto* pack = Unk_ProcessFromHandle(h);
    if (!pack) return;
    auto& ctrl = invAt<Unk_GamePropCtrl*>(m_pOwner, 0xfe0);
    I32 index = sub_07a96d0(ctrl, 2);
    const U8* def = index == -1 ? nullptr : ctrl->sub_07a9a80(index);
    const U8* table = def ? *(const U8* const*)(def + 0x88) : nullptr;
    bool alternate = sub_0472b10((U8*)m_pOwner + 0x2528)[0x88] != 0;
    U32 anim = table ? *(const U32*)(table + (alternate ? 0x2c : 0x28))
                     : (alternate ? 0xbf8e09b0 : 0xbdca87c6);
    Unk_SsAnimateParams params;
    params.m_animId = anim;
    params.m_fadeIn = 0;
    OverrideApOrigin(&params, m_apFrame);
    Unk_BoxedValue reply, value;
    auto sender = Unk_NetHandleOf(GetContextProcess());
    auto target = Unk_NetHandleOf(pack);
    value.m_type = 15;
    sub_0becb40((void**)&value.m_value, &params);
    sub_0a71ca0(&reply, sender.m_pRec, sender.m_id, 0x9a3f435, target.m_pRec, target.m_id,
                &value, &none[1], &none[2], &none[3]);
    sender = Unk_NetHandleOf(GetContextProcess());
    target = Unk_NetHandleOf(pack);
    sub_0becb20(Unk_AsBoxed(&value), Unk_NetHandleOf(m_pOwner));
    sub_0a71ca0(&reply, sender.m_pRec, sender.m_id, 0x46c1d53e, target.m_pRec, target.m_id,
                &value, &none[1], &none[2], &none[3]);
}

static U32 inventoryCollectibleId(const Unk_InvSelection& s)
{
    const U8* base = g_156abe0 + (I64)s.m_category * 0x21c0;
    return *(const U32*)(base + (sub_0626d10() ? 0xbb80 : 0x12c0) + (I64)s.m_10 * 0x48);
}

// @func 0x0045f140
void Unk_14b6400::vf_50()
{
    if (g_17152a0) return;
    if (!sub_07f4f20(1, false)) {
        auto& handle = invAt<Unk_ProcessHandle>(m_pOwner, 0xff8);
        if (Unk_ProcessFromHandle(handle)) {
            static_cast<PlayerBase*>(m_pOwner)->sub_046e3d0();
            auto& ctrl = invAt<void*>(m_pOwner, 0xfe0);
            sub_07aaaf0(ctrl, 2);
            I32 slot = sub_07a96d0(ctrl, 2);
            if (slot >= 0) {
                auto h = Unk_NetHandleOf(sub_07a9990(ctrl, slot));
                Unk_BoxedValue ret, args[4] = {};
                sub_0a71ca0(&ret, nullptr, 0, 0xc67dabf7, h.m_pRec, h.m_id,
                            &args[0], &args[1], &args[2], &args[3]);
            }
            vf_d8();
        }
    }
    m_state = 6;
    FactEntry entries[16];
    FactDictionary facts;
    facts.m_entries = entries;
    facts.m_count = 0;
    facts.m_capacity = 16;
    auto fact = [&](U32 key, U32 id) {
        Unk_BoxedValue value = {id, 0, 3};
        FactEntry entry(key, value);
        sub_0007480(&facts, &entry);
    };
    fact(0x7e50721d, m_lastCraftId);
    NpcAndNearestAlly selector(m_pOwner, 0, 0, 0);
    sub_00173a0(g_1565d90, 0x4fb3c6e8, &selector, &facts, nullptr);
    if (m_sel.m_10 >= 0 && sub_0649970() != 3) {
        fact(0x89e96364, inventoryCollectibleId(m_sel));
        fact(0xb01c028e, 0xcde4b742);
        {
            Unk_NpcManagerAccess access;
            U32 count = access.m_pMgr->m_numNpc;
            for (U32 i = 0; i != count; ++i) {
                auto* npc = sub_00c9250(access.m_pMgr, i);
                if (!npc || !(invAt<U8>(npc, 0x494) & 2) || invCall<bool>(npc, 0x6c0)) continue;
                if (npc->field_a8 == 0x14fef648) fact(0x794b37d3, 0x14fef648);
                if (npc->field_a8 == 0x1537bd2d) fact(0x990a9019, 0x1537bd2d);
                if (npc->field_a8 == 0xf2e3e280) fact(0x9dcb8dae, 0xf2e3e280);
            }
        }
        // Jump table at 0x10db8a4.
        static const U32 categories[] = {0x64c3b3c6, 0xa8a94382, 0x31cc30a1, 0xf4487c04};
        if ((U32)m_sel.m_category < 4) fact(0x624a7b75, categories[m_sel.m_category]);
        sub_0016fc0(g_1565d90, 0x270d50ea, &facts, &g_16207d0, nullptr);
        sub_04f4bd0(g_15eed78, 1, inventoryCollectibleId(m_sel), 0);
        m_sel.m_10 = -1;
    }
    auto& viewer = invAt<Unk_ProcessHandle>(g_156abe0, 0x16528);
    sub_0a7f5c0(viewer.m_pRec, viewer.m_id);
    sub_0af1c30(&g_181dc20, true);
    if (m_sel.m_viewing) {
        m_sel.m_viewing = false;
        sub_031be40(g_158d680 + 16, nullptr, true, 0, -1, 0, 0, 0, 1);
        sub_031c020(g_158d680 + 16, 1);
    }
    auto restore = [&](U32 id) {
        void* c = invAt<void*>(m_pOwner, 0x1088);
        invAt<void(*)(void*, U32, int)>(invAt<void*>(c, 0), 0x58)(c, id, 0);
    };
    if (m_mode == 1 && !sub_0a7f1e0(m_pOwner, 0xbc9990a7)) restore(invAt<U32>(m_pOwner, 0x27a4));
    else if (!m_mode && vf_78()) restore(5);
    U8* hud = g_15ff120 + invAt<U32>(m_pOwner, 0x27d4) * 0x5f0;
    invAt<float>(invAt<void*>(hud, 0x568), 0x1180) = 0;
}

// @func 0x00461aa0
void Unk_14b6400::vf_188(U8* hud)
{
    auto control = [&]() { return invAt<void*>(m_pOwner, 0x1088); };
    auto slot = [&](U32 index) {
        void* c = control();
        return invAt<Process*(*)(void*, U32)>(invAt<void*>(c, 0), 0x108)(c, index);
    };
    Process* selected = slot(4);
    int status = selected ? invCall<I32>(selected, 0x748) : -1;
    U8* other = sub_0699380(slot(7));
    int otherState = other ? (invAt<I32>(other, 0x7dc) > 0 || invAt<I32>(other, 0x7d8) > 0 ? 1 : 2) : 0;
    void* c = control();
    void* item = invAt<void*(*)(void*, U32)>(invAt<void*>(c, 0), 0x420)(c, 0xfc346332);
    int itemState = 0;
    if (item && invAt<bool>(item, 0x28)) {
        auto* obj = sub_067b840(slot(invAt<U32>(item, 0x2c)));
        itemState = (obj ? invAt<I32>(obj, 0x9b0) : invAt<I32>(item, 0x24)) > 0 ? 2 : 1;
    }
    void* extra = nullptr;
    if (auto* p = Unk_ProcessFromHandle(g_1579d40)) {
        void* owner = invAt<void*>(invAt<void*>(p, 0x610), 8);
        extra = invCall<void*>(invAt<void*>(owner, 0xb0), 0x108);
    }
    U32 oldMask = invAt<U32>(hud, 0xda4);
    invAt<U32>(hud, 0xda4) = invAt<U32>(hud, 0xdac) = 0;
    U8 flag = 0;
    if (selected) {
        invAt<U32>(hud, 0xd84) = sub_06c0f30(selected);
        auto* def = ((ProcessWeaponBase*)selected)->sub_06c10b0();
        if (def && !invAt<U16>(selected, 0x710)) flag = invAt<U8>(def, 0x28);
    } else invAt<U32>(hud, 0xd84) = 0;
    hud[0xdb6] = flag;
    hud[0xd90] = U8(m_recipeMask);
    invAt<float>(hud, 0xd88) = vf_130();
    U32 now = invAt<U32>(invAt<void*>(m_pOwner, 0xb0), 0x10);
    invAt<float>(hud, 0xd8c) = I32(now - m_438.m_value) / 300.f;
    FillHudInventoryState(&m_store, hud, status, otherState, itemState, control(), extra);

    hud[0xd94] = hud[0xd95] = hud[0xd96] = 0;
    if (Unk_ScriptPointerGet(&g_15dfc00)) {
        auto upgrades = []() { return (const Unk_InvUpgradeTable*)sub_00fad40(&g_15dfc00); };
        for (U32 i = 0; i < upgrades()->m_count; ++i) {
            const auto& u = upgrades()->m_pItems[i];
            if (u.m_kind > 2) continue;
            if (u.m_kind == 1) {
                if (u.m_id == 0x4a36b3a6 && g_15198f8.sub_00727f0() == 1) continue;
                if (u.m_id == 0x1410c6bd && g_15198f8.sub_00727f0() > 3) continue;
            }
            int group = u.m_kind == 2 ? 0 : 1 + u.m_kind;
            auto& count = invAt<int8_t>(hud, 0xd94 + group);
            hud[0x84 + 8 * group + count] = U8(i);
            hud[0x9c + 8 * group + count] = m_levels[i];
            if (group) {
                I32 next = m_levels[i] + 1;
                if (next < u.m_numLevels && invAt<I32>(hud, group == 1 ? 0xd98 : 0xd9c) >= u.m_pLevels[next].m_cost)
                    invAt<U32>(hud, group == 1 ? 0xdac : 0xda4) |= 1u << (count & 31);
            }
            ++count;
        }
    }
    U32 mask = invAt<U32>(hud, 0xda4);
    if (mask & ~oldMask) hud[0xda8] = 1;
    else if (!mask) hud[0xda8] = 0;

    auto* slots = invCall<Unk_InvWeaponSlotInfo*>(control(), 0x410);
    hud[0xdb1] = g_151dbf8.sub_038d710(0x6d3f69a5, Unk_NetHandleOf(m_pOwner), 0, nullptr) > 0;
    hud[0xdb0] = g_151dbf8.sub_038d710(0x656d9371, Unk_NetHandleOf(m_pOwner), 0, nullptr) > 0;
    auto* rows = (Unk_54efc0Entry*)(hud + 0xa68);
    auto* counts = (U32*)(hud + 0xd68);
    counts[0] = sub_054efc0(slots, 0, rows, 8);
    counts[1] = sub_054efc0(slots, 1, rows + 8, 8);
    for (U32 group = 0; group < 2; ++group)
        for (U32 i = 0; i < counts[group]; ++i) {
            auto& row = rows[group * 8 + i];
            if (auto* def = sub_06bf260(row.m_id)) row.m_ammo += vf_a8(invAt<U32>(def, 0x70));
        }
    auto* pad = (Unk_PlayerJoypad*)((U8*)m_pOwner + 0x1cb0);
    hud[0xdb4] = sub_07be550(pad, 0x8bb01e6f);
    hud[0xdb3] = sub_07be550(pad, 0x2ac6eb47);
    hud[0xdb5] = sub_07be550(pad, 0x09de40d4) || sub_07be550(pad, 0xdefdec3a);
    hud[0xd93] = g_156abe0[sub_0626d10() ? 0x1646c : 0x16458];
    sub_045ae10((Unk_InvHudPages*)hud, &m_sel, slots);
}

static void invSelectRecipe(Unk_InvSelection& selection, U32 id)
{
    auto* table = (const Unk_InvRecipeTable*)LookupPointer(Unk_NetIsNetGame() ? 0xf7331ce5 : 0xd173c974);
    if (!table) return;
    for (U32 i = 0; i < table->m_count; ++i)
        if (table->m_pItems[i].m_id == id) {
            selection.m_recipe = i;
            return;
        }
}

static U8* invCollectible(I32 category, I32 entry)
{
    U8* base = g_156abe0 + (I64)category * 0x21c0;
    return base + (sub_0626d10() ? 0xbb80 : 0x12c0) + (I64)entry * 0x48;
}

static void invOpenPage(Unk_14b6400& self, U32 current, U32& overlay)
{
    auto& sel = self.m_sel;
    sub_04f4bd0(g_15eed78, 1, 0x0b2238a9, 0);
    if (self.m_openId) invSelectRecipe(sel, self.m_openId);
    else if (current == 5)
        invSelectRecipe(sel, invCall<U32>(invAt<void*>(self.m_pOwner, 0x1088), 0x360));
    if (!(self.m_recipeMask & (1u << (sel.m_recipe & 31)))) {
        for (int i = 0; i < 32; ++i)
            if (self.m_recipeMask & (1u << i)) {
                sel.m_recipe = i;
                break;
            }
    }
    sub_0068af0(g_156abe0);
    bool craft = self.m_openId != 0;
    auto* hud = invAt<U8*>(g_15ffd00, 0x568);
    bool store = invAt<I32>(hud, 0x25f8) != 0;
    U32 screen = invAt<U32>(self.m_pOwner, 0x27d4);
    U32 msg = sub_0842aa0((Unk_NdMessageManager*)(g_1512d60 + screen * 0x1d0));
    if (msg == 0xd1ab73a0 || msg == 0xb8caa2df) {
        craft = true;
        invSelectRecipe(sel, msg == 0xd1ab73a0 ? 0x21056c8b : 0xad62aa44);
    }
    U32 pages[4];
    I32 count = sub_045b020(pages, 4, self.m_pOwner);
    for (I32 i = 0; i < count; ++i) {
        if ((craft && pages[i] == 0x730d98ff) || (store && pages[i] == 0xae4531e0)) {
            sel.m_page = i;
            break;
        }
        if (store) {
            I32 rows = invAt<I32>(hud, 0x258c);
            U32 id = invAt<U32>(hud, 0x2620);
            for (I32 j = 0; j < rows; ++j)
                if (invAt<U32>(hud, 0x24fc + 0x24*j) == id) { sel.m_row = j; break; }
            for (U32 j = 0; j < invAt<U32>(hud, 0x25b0); ++j) {
                void* booster = sub_0403a80(g_15dd368, 0, j, -1);
                if (booster && invAt<U32>(booster, 4) == id) {
                    sel.m_row = invAt<I32>(hud, 0x258c) + j;
                    break;
                }
            }
        }
        auto* ev = sub_0611b80((Unk_GameHud*)g_15ff120);
        if (!ev) sel.m_0e = false;
        else if (ev->m_30 == 5 && pages[i] == 0x730d98ff) {
            sel.m_page = i;
            invSelectRecipe(sel, ev->m_00);
        } else if (ev->m_30 == 6 && pages[i] == 0xf5c07c3a) {
            void* rec = sub_0069180(g_156abe0, ev->m_00);
            if (!rec || invAt<I32>(rec, 0x2c) == 4) continue;
            sel.m_page = i;
            sel.m_viewing = sel.m_0e = true;
            if (ev->m_2c) {
                overlay = sub_04b0050("inventory-immediate-lookat");
                sel.m_0f = true;
            }
            sel.m_category = ev->m_24;
            sel.m_entry = ev->m_28;
            invAt<float>(hud, 0x1814 + 4 * sel.m_category) = 1;
            auto record = [&]() { return invCollectible(sel.m_category, sel.m_entry); };
            if (invAt<I32>(record(), 0x34) != 2) sel.m_10 = sel.m_entry;
            U8* r = record();
            float x = invAt<float>(r, 0x20), y = invAt<float>(r, 0x24), z = invAt<float>(r, 0x28);
            float w = invAt<float>(record(), 0x2c);
            sub_031be40(g_158d680 + 16, invAt<const char*>(record(), 0x10), true, 0, -1, x, y, z, w);
        }
    }
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        bool busy;
        {
            Unk_NpcManagerAccess access;
            busy = sub_00c9e40(access.m_pMgr);
        }
        if (!busy) {
            NpcAndNearestAlly selector(self.m_pOwner, 0, 0, 0);
            sub_00173a0(g_1565d90, 0x49145b99, &selector, nullptr, nullptr);
        }
    }
    self.m_lastCraftId = 0;
}

// @func 0x0045c590
void Unk_14b6400::vf_40()
{
    auto screen = [&]() { return invAt<U32>(m_pOwner, 0x27d4); };
    Unk_CameraFixedStartInfo start;
    auto* mgr = GetPtr(screen());
    Unk_CameraLocation camera = mgr ? invAt<Unk_CameraLocation>(mgr, 0x120) : Unk_CameraLocation();
    start.m_loc = camera.m_loc;
    start.field_18 = start.field_50 = true;
    start.field_52 = false;
    start.m_fov = camera.GetFov();
    void* type = &g_162d1a0;
    uint64_t blend = 0x200000000ull;
    sub_028c780(screen(), &type, 1, &blend, &start);

    Unk_BoxedValue reply, none[4] = {};
    auto h = Unk_NetHandleOf(m_pOwner);
    sub_0a71ca0(&reply, nullptr, 0, 0x993613bc, h.m_pRec, h.m_id,
                &none[0], &none[1], &none[2], &none[3]);
    bool backpack = sub_0becf20(Unk_AsBoxed(&reply), false);
    U32 overlay = sub_04b0050("inventory-backpack");
    if (m_workbench) overlay = sub_04b0050("inventory-workbench");
    else if (!backpack) overlay = sub_04b0050("inventory-no-backpack");
    m_200 = false;
    sub_07f4e80(0, true);
    sub_07f4e80(1, false);
    m_128 = false;
    m_apFrame = m_pOwner->m_boundFrame;
    m_apOffset = _mm_setzero_ps();
    SetState(0);
    sub_0777390(&g_1642b90, 0x0b55dc4a, &none[0], &none[1], &none[2], &none[3]);
    __m128 q = sub_074a020(screen()).m_rot.m;
    float x = q[0], y = q[1], z = q[2], w = q[3];
    __m128 axis = _mm_setr_ps(x*z + w*y, 0, -(x*x + y*y), y*z - w*x);
    __m128 forward = _mm_setr_ps(0,0,1,0);
    axis = axis + axis + forward;
    Unk_Vec4 dir = UnkV_NormalizeOr(axis, UnkV_Dot3(axis, axis), forward);
    m_apFrame.sub_0a7c0a0(sub_0c6e230(dir, _mm_setr_ps(0,1,0,0), true));
    if (sub_0a7f280(m_pOwner) == 0xf60bc7de) {
        void* c = invAt<void*>(m_pOwner, 0x1190);
        if (auto* edge = c ? invCall<void*>(c, 0x88) : nullptr) {
            auto& handle = invAt<Unk_ProcessHandle>(edge, 0x40);
            if (Unk_ProcessFromHandle(handle)) {
                __m128 d = invAt<Unk_Vec4>(edge, 0x30).m * _mm_set1_ps(invAt<float>(g_15f5110, 0x338));
                m_apOffset = UnkQ_Rotate(m_pOwner->m_boundFrame.GetParentSpace()->m_rot.m, d);
                m_apFrame.m_loc.m_pos.m += m_apOffset.m;
            }
        }
    }
    if (backpack) {
        CreateAction(0);
        auto* move = NewMove();
        void* memory = ::operator new(sizeof(Unk_CommonAction));
        auto* update = new Unk_14b8da8(0xa256bb87, &m_apFrame, .2f, .5f, 0, false, false);
        sub_07f4cd0(0, new (memory) Unk_CommonAction(move, nullptr, update));
    }
    m_4f0 = true;
    U32 current = invCall<U32>(invAt<void*>(m_pOwner, 0x1088), 0x98);
    m_sel.m_10 = -1;
    m_sel.m_0e = m_sel.m_0f = m_508 = false;
    if (m_mode == 1) invCall<void>(invAt<void*>(m_pOwner, 0x1088), 0x1b8);
    else if (!m_mode) invOpenPage(*this, current, overlay);
    invAt<Unk_AnimOverlays*>(sub_07dcc00(m_pOwner), 0x48)->sub_09ee180(overlay, false);
    if (backpack && !m_sel.m_0f) {
        Locator loc = m_apFrame.GetLocatorWs();
        static_cast<PlayerBase*>(m_pOwner)->sub_046de50(&loc);
    }
    auto& handle = invAt<Unk_ProcessHandle>(m_pOwner, 0xff8);
    auto* pack = Unk_ProcessFromHandle(handle);
    if (!pack) return;
    auto& ctrl = invAt<Unk_GamePropCtrl*>(m_pOwner, 0xfe0);
    I32 index = sub_07a96d0(ctrl, 2);
    const U8* def = index == -1 ? nullptr : ctrl->sub_07a9a80(index);
    const U8* table = def ? *(const U8* const*)(def + 0x88) : nullptr;
    bool alternate = sub_0472b10((U8*)m_pOwner + 0x2528)[0x88] != 0;
    Unk_SsAnimateParams params;
    params.m_animId = table ? *(const U32*)(table + (alternate ? 0x24 : 0x20))
                            : (alternate ? 0x63e942ee : 0x61adcc98);
    params.m_fadeIn = 0;
    OverrideApOrigin(&params, m_apFrame);
    auto sender = Unk_NetHandleOf(GetContextProcess());
    auto target = Unk_NetHandleOf(pack);
    Unk_BoxedValue value;
    value.m_type = 15;
    sub_0becb40((void**)&value.m_value, &params);
    sub_0a71ca0(&reply, sender.m_pRec, sender.m_id, 0x9a3f435, target.m_pRec, target.m_id,
                &value, &none[1], &none[2], &none[3]);
    sub_0ad0350(sub_07e0050(pack), -1);
}

static void invSound(Character* player, U32 id)
{
    U64 mem[0x220 / 8];
    sub_0702e10((Unk_SfxSpawnInfo*)mem, id, Unk_NetHandleOf(player), 0, 0x658ac43c, 3);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)mem, nullptr);
}

static bool invInput(Character* player, U32 id, bool ignoreDisable = false)
{
    return sub_07be4e0((Unk_PlayerJoypad*)((U8*)player + 0x1cb0), id, ignoreDisable);
}

static Unk_Joypad* invPad(Character* player)
{
    U8* pads = invAt<U8*>(&g_1524a70, 0x18);
    return (Unk_Joypad*)(pads + (I64)invAt<I32>(player, 0x1cc0) * 0x310 + 0x830);
}

static void invDialogue(Unk_14b6400& self)
{
    auto& p = self.m_pOwner;
    self.m_sel.m_15 = sub_0023ae0(p, 0) && sub_0027960(sub_0023ae0(p, 0), 0x270d50ea);
    if (!self.m_4f2 && !self.m_4f3) return;
    auto* cfg = invAt<void*>(invAt<void*>((void*)LookupPointer(0x9353ed16), 0x5e8), 0);
    I32 now = invAt<I32>(sub_0a74fc0(), 0x10);
    if (self.m_4f2 && !sub_07a0260(g_1524a70.field_48, StringToStringId(self.m_4f8, true)))
        self.m_500.m_value = now;
    if (now <= self.m_500.m_value + int(invAt<float>(cfg, 0x550) * 300)) return;
    U32 id = invAt<U32>(invCollectible(self.m_sel.m_category, self.m_sel.m_entry), 0);
    if (self.m_4f2) {
        auto* node = sub_0834db0(g_164a780, 0x1d13c000, 0xd693a4e5);
        if (!node || !sub_0837ad0(node) || id != 0x2667c554) {
            FactEntry entries[16];
            FactDictionary facts;
            facts.m_entries = entries;
            facts.m_count = 0;
            facts.m_capacity = 16;
            Unk_BoxedValue item = {self.m_4f4, 0, 3}, action = {0xcde4b742, 0, 3};
            FactEntry a(0x89e96364, item);
            sub_0007480(&facts, &a);
            FactEntry b(0xb01c028e, action);
            sub_0007480(&facts, &b);
            sub_0016fc0(g_1565d90, 0x270d50ea, &facts, &g_16207d0, nullptr);
        }
        self.m_4f2 = false;
    } else self.m_4f3 = false;
    sub_04f4bd0(g_15eed78, 1, sub_0be8610(self.m_4f4, "-dialog", true), 0);
    void* profile = (void*)LookupPointer(0xbe7d5618);
    bool save = !invCall<bool>(g_156a488, 0x50);
    AddPickedUpProfile(g_156abe0, id, save, profile ? invAt<U32>(profile, 8) : 0);
}

static void invShowPack(Unk_14b6400& self, bool showProp)
{
    if (showProp) sub_07aaa10(invAt<void*>(self.m_pOwner, 0xfe0), 2);
    auto h = invAt<Unk_ProcessHandle>(self.m_pOwner, 0xff8);
    if (auto* p = Unk_ProcessFromHandle(h)) sub_0ad0450(sub_07e0050(p), -1);
    self.vf_d8();
}

// Candidate search at 0x45dffe and 0x45ec5d. Keep the last eligible row before the selected
// one in the scan direction. A first match past the current row also permits wrapping.
static int invCycleRow(const Unk_54efc0Entry* rows, int count, int slot, int selected, int step)
{
    int candidate = -1;
    for (int i = step > 0 ? 0 : count - 1; i >= 0 && i < count; i += step) {
        if (candidate >= 0 && i == selected) break;
        if (rows[i].m_slot < 0 || rows[i].m_slot == slot) candidate = i;
    }
    return candidate;
}

static void invUpdateSlots(Unk_14b6400& self)
{
    auto& p = self.m_pOwner;
    auto control = [&]() { return invAt<void*>(p, 0x1088); };
    auto& slot = invAt<I32>(p, 0x27a4);
    auto& selected = invAt<I32>(p, 0x27ac);
    Unk_54efc0Entry rows[8];
    auto list = [&]() {
        void* collection = invCall<void*>(control(), 0x410);
        void* c = control();
        void* item = invAt<void*(*)(void*, I32)>(invAt<void*>(c, 0), 0x108)(c, slot);
        return sub_054efc0(collection, item ? sub_06c1220(item) : -1, rows, 8);
    };
    auto commit = [&]() {
        if (rows[selected].m_slot == slot) return;
        void* c = control();
        invAt<void(*)(void*, I32)>(invAt<void*>(c, 0), 0x148)(c, slot);
        c = control();
        invAt<void(*)(void*, I32, U32)>(invAt<void*>(c, 0), 0x440)(c, slot, rows[selected].m_id);
    };
    if (!invInput(p, 0x050ca8ea)) {
        if (slot < 0 || selected < 0) return;
        list();
        commit();
        selected = -1;
        self.vf_60(false);
        return;
    }
    if (slot < 0 || selected < 0) return;
    int direction = invInput(p, 0x09de40d4) ? -1 : invInput(p, 0xdefdec3a) ? 1 : 0;
    if (direction) {
        int count = list();
        int next = invCycleRow(rows, count, slot, selected, -direction);
        if (next < 0) return;
        selected = next;
        invAt<I32>(p, 0x27b0) = g_156a480->field_a0;
        invAt<I32>(p, 0x27b8) = direction;
        invAt<I32>(&g_15198f8, 0x28) = invAt<I32>(GetContextProcess()->field_b0, 0x10);
        invSound(p, 0x26ff91de);
        return;
    }
    bool right = invInput(p, 0x8bb01e6f);
    if (!right && !invInput(p, 0x2ac6eb47)) return;
    int group = slot > 1;
    int next = right ? (group ? (2 | ((slot & ~1) == 2)) : (slot != 1) * 2)
                     : (group ? (slot == 3) * 2 : 1);
    if (next == slot) return;
    void* c = control();
    if (!invAt<bool(*)(void*, int)>(invAt<void*>(c, 0), 0x448)(c, next)) return;
    auto* collection = invCall<void*>(control(), 0x410);
    int count = sub_054efc0(collection, sub_054f530(next), rows, 8);
    int row = 0;
    bool available = false;
    for (int i = 0; i < count; ++i) {
        if (rows[i].m_slot == next) row = i;
        else if (invAt<U8>(&rows[i], 0x28)) available = true;
    }
    if (!available) return;
    sub_054efc0(collection, group, rows, 8);
    commit();
    slot = next;
    invAt<I32>(p, 0x2798) = next;
    selected = row;
    c = control();
    invAt<void(*)(void*, int)>(invAt<void*>(c, 0), right ? 0x140 : 0x130)(c, next);
    invAt<I32>(p, 0x27b4) = g_156a480->field_a0;
    invSound(p, right ? 0x1a920368 : 0x9658bf3a);
}

// @func 0x0045d850
void Unk_14b6400::vf_48()
{
    m_4f0 = false;
    auto layer = [&]() { return sub_09fad80(sub_07dcc00(m_pOwner)); };
    if (auto* active = layer()) sub_09cd890(active);
    auto screenHud = [&]() { return g_15ff120 + invAt<U32>(m_pOwner, 0x27d4) * 0x5f0; };
    U8* hud = screenHud();
    auto& view = invAt<U8*>(hud, 0x568);
    invAt<I32>(view, 0x1184) = m_434;
    invAt<I32>(view, 0x1188) = m_438.m_value;
    sub_0af1e10(&g_181dc20);
    const float* timing = (const float*)LookupPointer(0x75435dfa);
    auto clock = invAt<void*>(m_pOwner, 0xb0);
    auto transition = [&](U32 state) {
        m_state = state;
        m_stateStamp.m_value = invAt<I32>(clock, 0x10);
    };
    auto opacity = [&](float t) { invAt<float>(view, 0x1180) = t; };
    auto control = [&]() { return invAt<void*>(m_pOwner, 0x1088); };
    // Dispatch by the six offsets in 0x10db88c.
    switch (m_state) {
    case 0:
    case 2:
        if (m_mode == 1) {
            invAt<I32>(m_pOwner, 0x2790) = invAt<I32>(sub_0a74fc0(), 0x10);
            opacity(0);
            if (m_state) {
                invUpdateSlots(*this);
                return;
            }
            float t = (invAt<I32>(clock, 0x10) - m_stateStamp.m_value) / 300.f / timing[0];
            if (t >= 1) {
                transition(2);
                auto* collection = invCall<void*>(control(), 0x410);
                auto& slot = invAt<I32>(m_pOwner, 0x27a4);
                void* c = control();
                void* current = invAt<void*(*)(void*, I32)>(invAt<void*>(c, 0), 0x108)(c, slot);
                Unk_54efc0Entry rows[8];
                int n = sub_054efc0(collection, current ? sub_06c1220(current) : -1, rows, 8);
                bool available = false;
                for (int i = 0; i < n; ++i) {
                    if (rows[i].m_slot == slot) {
                        invAt<I32>(m_pOwner, 0x27ac) = i;
                        invAt<I32>(m_pOwner, 0x27b4) = g_156a480->field_a0;
                    } else if (rows[i].m_slot < 0) available = true;
                }
                if (!available) invAt<I32>(m_pOwner, 0x27ac) = -1;
            } else if (t > .3f) invShowPack(*this, true);
            return;
        }
        if (m_mode != 0) return;
        sub_0af4740(hud, 0x40);
        if (!m_state) {
            float t = (invAt<I32>(clock, 0x10) - m_stateStamp.m_value) / 300.f / timing[0];
            if (t >= 1) {
                opacity(1);
                transition(2);
                sub_0462d80(invPad(m_pOwner));
            } else {
                if (t > (sub_049e590(m_pOwner) ? .1f : .3f)) {
                    invShowPack(*this, !m_sel.m_0f);
                    sub_0462d80(invPad(m_pOwner));
                }
                opacity(t);
            }
        } else {
            opacity(1);
            sub_0462d80(invPad(m_pOwner));
            invDialogue(*this);
        }
        if (invInput(m_pOwner, 0xd19c7696, true) || invInput(m_pOwner, 0x210a1589, true)) {
            auto* active = layer();
            auto h = Unk_NetHandleOf(m_pOwner);
            Unk_BoxedValue ret, args[4] = {};
            sub_0a71ca0(&ret, nullptr, 0, 0x993613bc, h.m_pRec, h.m_id,
                        &args[0], &args[1], &args[2], &args[3]);
            if (sub_0becf20(Unk_AsBoxed(&ret), false) &&
                (!active || sub_09cd890(active) != 0xfd8a8902)) return;
            if (vf_78()) vf_68();
            else vf_60(invInput(m_pOwner, 0x210a1589, true));
        }
        return;
    case 1: {
        sub_0af4740(hud, 0x40);
        bool held = invInput(m_pOwner, 0xbe3728e6, true);
        if (held) {
            float time = timing[2] * g_151dbf8.sub_038d490(0x081f23da, Unk_NetHandleOf(m_pOwner), 1, nullptr);
            if (!m_468) {
                auto* recipe = vf_160(m_sel.m_recipe);
                if (recipe && recipe->m_kind == 2)
                    time *= g_151dbf8.sub_038d490(0xc9b59a9f, Unk_NetHandleOf(m_pOwner), 1, nullptr);
            }
            I32 now = invAt<I32>(invAt<void*>(m_pOwner, 0xb0), 0x10);
            if (now - m_stateStamp.m_value <= I32(time * 300)) {
                opacity(1);
                return;
            }
            if (!m_468) vf_128();
            else if (m_468 == 1) {
                auto* menu = invAt<U8*>(screenHud(), 0x568);
                vf_1c0(invAt<int8_t>(menu, 0x1768), 1);
                invAt<I32>(menu, 0x176c) = g_156a480->field_a0;
            }
        }
        sub_07f4e80(0, true);
        CreateAction(1);
        void* memory = ::operator new(sizeof(Unk_CommonAction));
        auto* update = new Unk_14b8da8(0xfd8a8902, &m_apFrame, .6f, .6f, 0, false, false);
        auto* move = new Unk_14b9018;
        auto* finish = new Unk_14b8ce8(0xfd8a8902);
        sub_07f4cd0(0, new (memory) Unk_CommonAction(move, finish, update));
        transition(2);
        if (held) invSound(m_pOwner, 0x8b3f5342);
        sub_0a7f5c0(m_pSoundRec, m_soundId);
        opacity(1);
        return;
    }
    case 3: {
        float phase = sub_09fbd50(layer())->sub_09e2e50();
        float t = sub_09cd890(layer()) == 0x7e31f0d9 ? 1 - phase : 0;
        if (t <= 0) transition(6);
        else if (!m_mode) {
            sub_0af4740(hud, 0x40);
            opacity(t > 0 ? (t < 1 ? t : 1) : 0);
        } else opacity(0);
        return;
    }
    case 5:
        if (!m_mode) {
            sub_0af4740(hud, 0x40);
            void* c = control();
            invAt<void(*)(void*, int, bool)>(invAt<void*>(c, 0), 0x70)(c, -1, true);
            c = control();
            invAt<void(*)(void*, int)>(invAt<void*>(c, 0), 0x1b0)(c, 5);
        } else opacity(0);
        vf_60(false);
        return;
    default:
        return;
    }
}
