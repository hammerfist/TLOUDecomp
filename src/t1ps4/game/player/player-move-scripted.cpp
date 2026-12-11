// t1ps4/src/game/player/player-move-scripted.cpp (TU 533, 0x5202c0..0x521533, 32 functions).
// Reconstruction by o55-gply-11.  Path: assert file string
// 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-move-scripted.cpp' (SetMove).
//
// The player's scripted moves: a 0x100-byte buffer with its own allocator at player +0x28d0
// (Unk_ScriptedMoveSlot, unk/game-player.h) holding one scripted move object
// (Unk_ScriptedMoveBase; this TU's own move to a BoundFrame is Unk_14bd5b8, 0x70 bytes), and the
// Player state "ScriptMove" (record g_15f5460 registered as 'Player' / 'ScriptMove', priority 0;
// state object Unk_PlayerScriptMove, 0xf0 bytes, vtable 0x14bd4d0) that runs it.  The state embeds
// at +0x20 an object with its own vtable 0x14bd578 (6 slots, no destructor; offset-to-top 0, so a
// member, not a base) that the state passes to the player's move action controller (+0x1190,
// slot +0xf8 in the Update).
//
// State vtable 0x14bd4d0 (19 slots): D1 0x520810, D0 0x520820, OnEvent 0x54e610 (player-active.cpp),
// Enter 0x520840, Exit 0x520940, Update 0x5209b0, Relocate 0xa7d4d0, +0x38 0x439c20, +0x40 0x520d50,
// +0x48 0x444480 and +0x50 0x54e5f0 (other TUs: the state may derive from an intermediate Player
// state class [I]; declared here on Unk_PlayerStateBase), then the shared Player state slots.
// Member vtable 0x14bd578: 0x520d70, 0x520e20, 0x520e30, 0x520e40, 0x520e50, 0x520e60.
// Move vtable 0x14bd5b8: 0x521460, 0x521470, 0x521480, 0x521490, 0x5214b0, 0x441550, 0x4416a0,
// 0x4416b0 (TU 458), 0x5214c0, 0x5214d0, 0x5214e0.
//
// 0x520590, Enter 0x520840, Update 0x5209b0, 0x520d70, 0x520e70 and 0x521330 reconstructed by
// o55-gmac-1 once MoveActionController (player +0x1190 is a subclass of it: factory 0x500180 calls
// its constructor 0x7f4ad0, vtable 0x14bc300) moved to unk/gamelib-player.h; that subclass's own
// slots (+0xd8 no arguments [V 0x501b60], +0xe0, +0xf0, +0xf8 the member at +0x20 [V 0x501c30])
// are still called through the vtable.  The player-move-mode.cpp (TU 468, +0x2528) calls are
// declared in unk/game-player.h from their abi evidence.
//
// Names with evidence: Player / ScriptMove (state registration strings; DB names of 0x5202c0,
// 0x520810, 0x520820), SetMove and m_buffer (assert).  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, sub_0a7f2c0
#include "unk/game-object.h"      // Unk_ProcessStateObj, Unk_StateRecord, sub_001b9a0, sub_0a802a0
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/startup.h"          // PushAllocator, PopAllocator
#include "unk/state-script.h"     // sub_076ec60
#include "unk/ndlib-util.h"       // StringToStringId
#include "unk/game-player.h"      // Unk_PlayerStateBase, Unk_ScriptedMoveSlot, Unk_ScriptedMoveBase
#include "unk/gamelib-player.h"   // MoveActionController (player +0x1190), sub_07f9960
#include "unk/joint-modifiers.h"  // sub_0a74fc0 (Clock)
#include "unk/anim-layer.h"       // sub_09fad80, sub_09ce110, sub_09cd8b0, sub_09fbd50, sub_09f99e0, sub_09dc5f0
#include "unk/camera.h"           // sub_028c780, g_158ad80

void* operator new(size_t size);

#define PLAYER_MOVE_SCRIPTED_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-move-scripted.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// In-range pointer relocation (src/AGENTS.md idiom).
template <class T>
static inline void Unk_RelocPtr(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// Z axis of a rotation quaternion (x, y, z, w), as inlined (same sequence as player-flame.cpp's
// QuatAxisZ).
static inline __m128 QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// World position / rotation of a frame (each call fills its own Locator, as inlined: the original
// reuses one stack slot for every call).
static inline __m128 PosWs(BoundFrame& frame)
{
    Locator loc = frame.GetLocatorWs();
    return loc.m_pos.m;
}
static inline __m128 RotWs(BoundFrame& frame)
{
    Locator loc = frame.GetLocatorWs();
    return loc.m_rot.m;
}

// Horizontal (XZ) distance between a and b, as inlined (sqrt as x * rsqrt(x), 0 below FLT_MIN).
static inline float DistXz(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(a, b);
    __m128 sq = _mm_mul_ps(d, d);
    return _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))));
}

// Three-dimensional distance between a and b, as inlined in Update.
static inline float Dist3(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(a, b);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}

// This TU's scripted move: hold the player at a frame (vtable 0x14bd5b8, 0x70 bytes [V 0x5204f5]).
class Unk_14bd5b8 : public Unk_ScriptedMoveBase
{
public:
    explicit Unk_14bd5b8(const BoundFrame& frame) : m_frame(frame) {}
    virtual ~Unk_14bd5b8();
    virtual void    Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);   // +0x10 0x521480
    virtual Locator vf_18();                                               // +0x18 0x521490
    virtual bool    vf_20(Character* pPlayer);                             // +0x20 0x5214b0
    virtual void    vf_40(Character* pPlayer);                             // +0x40 0x5214c0
    virtual void    vf_48(Character* pPlayer);                             // +0x48 0x5214d0
    virtual bool    vf_50(Character* pPlayer);                             // +0x50 0x5214e0

    U64        pad_08;
    BoundFrame m_frame;   // +0x10 [V]
};

// Object embedded at +0x20 of the state (vtable 0x14bd578, 6 slots).  File-local view; offsets
// relative to the object (the state's next member is at +0x80 [V 0x5202fb]).  Roles [I].
class Unk_14bd578
{
public:
    virtual void     vf_00(Character* pPlayer);   // 0x520d70 within field_54 of the target or not
    virtual Unk_Vec4 vf_08();                     // 0x520e20 field_10
    virtual Unk_Vec4 vf_10();                     // 0x520e30 field_20
    virtual bool     vf_18();                     // 0x520e40 false
    virtual Unk_Vec4 vf_20();                     // 0x520e50 (0, 0, 1, 0)
    virtual bool     vf_28();                     // 0x520e60 false

    void  sub_0520e70(Character* pPlayer);         // update field_10 / field_20 [I]
    float sub_0521330(Character* pPlayer);         // distance to the end of the current animation [I]

    U64      pad_08;
    Unk_Vec4 field_10;   // +0x10 [V 0x520e20]
    Unk_Vec4 field_20;   // +0x20 [V 0x520e30]
    Unk_Vec4 field_30;   // +0x30 [V 0x520840] the move's locator position
    Unk_Vec4 field_40;   // +0x40 [V 0x520840] the move's locator rotation
    bool     field_50;   // +0x50 [V 0x520840] true
    bool     field_51;   // +0x51 [V 0x520840] the move's vf_28
    U8       pad_52[2];
    float    field_54;   // +0x54 [V 0x520840] the move's vf_30
};

// State "ScriptMove" (0xf0 bytes [V 0x5202ca]).  File-local view.
class Unk_PlayerScriptMove : public Unk_PlayerStateBase
{
public:
    Unk_PlayerScriptMove() : field_80(0), field_84(0) {}
    virtual ~Unk_PlayerScriptMove();
    virtual void Enter();    // +0x18 0x520840
    virtual void Exit();     // +0x20 0x520940
    virtual void Update();   // +0x28 0x5209b0
    virtual void vf_40();    // +0x40 0x520d50
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);

    U64         pad_18;
    Unk_14bd578 m_20;         // +0x20 [V] (0x58 bytes used, sizeof 0x60 with its alignment)
    U32         field_80;     // +0x80 [V] clock frame at the end of Enter [I]
    U32         field_84;     // +0x84 [V] clock frame at the start of Enter / of the last move [I]
    U8          pad_88[8];
    BoundFrame  m_frame90;    // +0x90 [V] the player's frame at Enter
};

Unk_StateRecord g_15f5460;

// @func 0x005202c0 sym=_ZN20Unk_PlayerScriptMove12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerScriptMove::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerScriptMove* s = new Unk_PlayerScriptMove;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x00520320
bool sub_0520320(Process* p)
{
    return sub_0a802a0(p, &g_15f5460);
}

// @func 0x00520330
// Destroys the current move (destructor only: its memory is the buffer), binds the allocator to
// the buffer again and makes it current.
void Unk_ScriptedMoveSlot::sub_0520330()
{
    sub_0520390();
    m_heap.sub_0c7ec20(m_buffer, 0x100);
    PushAllocator((Unk_Allocator*)&m_heap, "", 0, "");
}

// @func 0x00520390
void Unk_ScriptedMoveSlot::sub_0520390()
{
    if (m_pMove != NULL) {
        m_pMove->~Unk_ScriptedMoveBase();
        m_pMove = NULL;
    }
}

// @func 0x005203c0
void Unk_ScriptedMoveSlot::sub_05203c0()
{
    PopAllocator();
}

// @func 0x005203d0
void Unk_ScriptedMoveSlot::SetMove(Unk_ScriptedMoveBase* pScriptedMove)
{
    RECON_ASSERT(reinterpret_cast<U8*>(pScriptedMove) >= m_buffer &&
                     reinterpret_cast<U8*>(pScriptedMove) < (m_buffer + sizeof(m_buffer)),
                 "reinterpret_cast<U8*>(pScriptedMove) >= m_buffer && reinterpret_cast<U8*>(pScriptedMove) < (m_buffer + sizeof(m_buffer))",
                 PLAYER_MOVE_SCRIPTED_FILE, "SetMove", 0x152);
    m_pMove = pScriptedMove;
}

// @func 0x00520430
void Unk_ScriptedMoveSlot::sub_0520430(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pMove != NULL) {
        m_pMove->Relocate(delta, lo, hi);
        Unk_RelocPtr(m_pMove, delta, lo, hi);
    }
}

// @func 0x00520490
// Builds an Unk_14bd5b8 at frame in the player's scripted-move buffer, calls player-move-mode
// sub_0473160(+0x2528, false, false) and stores b at player +0x1030 (role UNRESOLVED).
void sub_0520490(Character* pPlayer, const BoundFrame& frame, bool b)
{
    Unk_ScriptedMoveSlot& slot = UNK_AT(Unk_ScriptedMoveSlot, pPlayer, 0x28d0);
    slot.sub_0520330();
    Unk_14bd5b8* pMove = new Unk_14bd5b8(frame);
    sub_0473160((U8*)pPlayer + 0x2528, false, false);
    slot.SetMove(pMove);
    slot.sub_05203c0();
    UNK_AT(bool, pPlayer, 0x1030) = b;
}

// @func 0x00520590
// As sub_0520490, but the move's frame is target placed at the player's position and turned to
// face (in the XZ plane) from the player to the target (the player's forward when they coincide).
// Callers: the script natives player-turn-to / wait-player-turn-to.
void sub_0520590(Character* pPlayer, BoundFrame& target)
{
    Unk_ScriptedMoveSlot& slot = UNK_AT(Unk_ScriptedMoveSlot, pPlayer, 0x28d0);
    slot.sub_0520330();
    Unk_14bd5b8* pMove = new Unk_14bd5b8(target);
    BoundFrame& frame = pPlayer->m_boundFrame;
    Unk_Vec4 pos = PosWs(frame);
    pMove->m_frame.sub_0a7c000(pos);
    __m128 targetPos = PosWs(target);
    __m128 d = _mm_blend_ps(_mm_sub_ps(targetPos, PosWs(frame)), _mm_setzero_ps(), 0xa);
    __m128 fwd = QuatAxisZ(RotWs(frame));
    Unk_Vec4 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), fwd);
    Unk_Vec4 rot = sub_0c6e0b0(dir);
    pMove->m_frame.sub_0a7c0a0(rot);
    sub_0473160((U8*)pPlayer + 0x2528, false, false);
    slot.SetMove(pMove);
    slot.sub_05203c0();
}

// @func 0x00520810 sym=_ZN20Unk_PlayerScriptMoveD1Ev
Unk_PlayerScriptMove::~Unk_PlayerScriptMove()
{
}

// @func 0x00520820 sym=_ZN20Unk_PlayerScriptMoveD0Ev

// @func 0x00520840
// Clears the player's move actions (channel 0, any owner), resets the base anim layer, takes the
// target, radius and flags from the scripted move and updates the directions; then slot +0xd8 of
// the player's move action controller, and remembers the clock frame and the player's frame.
void Unk_PlayerScriptMove::Enter()
{
    field_84 = sub_0a74fc0()->m_frame;
    Character* pPlayer = static_cast<Character*>(m_pOwner);
    UNK_AT(MoveActionController*, pPlayer, 0x1190)->sub_07f4e80(0, true);
    sub_09ce110(sub_09fad80(sub_07dcc00(pPlayer)), 0xff);
    Unk_ScriptedMoveBase* pMove = UNK_AT(Unk_ScriptedMoveSlot, pPlayer, 0x28d0).m_pMove;
    pMove->vf_40(pPlayer);
    Locator loc = pMove->vf_18();
    bool b = pMove->vf_28();
    float radius = pMove->vf_30();
    m_20.field_30 = loc.m_pos;
    m_20.field_40 = loc.m_rot;
    m_20.field_50 = true;
    m_20.field_51 = b;
    m_20.field_54 = radius;
    m_20.sub_0520e70(pPlayer);
    MoveActionController* pCtrl = UNK_AT(MoveActionController*, pPlayer, 0x1190);
    UNK_VCALL(void, pCtrl, 0xd8)(pCtrl);
    field_80 = sub_0a74fc0()->m_frame;
    m_frame90 = pPlayer->m_boundFrame;
}

// @func 0x00520940
// Calls slot +0xe0 of the player's move action controller (+0x1190); unless the pending state is
// 0x8772b249, ends the scripted move (its vf_48) and destroys it.
void Unk_PlayerScriptMove::Exit()
{
    Process* pPlayer = m_pOwner;
    void* pCtrl = UNK_AT(void*, pPlayer, 0x1190);
    UNK_VCALL(void, pCtrl, 0xe0)(pCtrl);
    if (sub_0a7f2c0(pPlayer) != 0x8772b249) {
        Unk_ScriptedMoveSlot& slot = UNK_AT(Unk_ScriptedMoveSlot, pPlayer, 0x28d0);
        if (slot.m_pMove != NULL) {
            slot.m_pMove->vf_48((Character*)pPlayer);
            slot.sub_0520390();
        }
    }
}

// @func 0x005209b0
// Per frame: notifies the player's +0x10b0 object (slot +0x58 or +0x98 by a debug byte), stores
// the player's height at +0x1070, calls the camera interface; restarts the stuck timer when the
// player moved more than 1 m, and after 0x5dd clock ticks (5 s at 300 Hz) without moving puts the
// player at the target.  The move ends when the player faces the target direction (dot > 0.95,
// field_50) within 0.5 (0.05 with field_51) of the target, or when the move's vf_20 says so;
// otherwise the move action controller is driven (slot +0xf8) and the player is updated.
// Finally the common Player state update.
void Unk_PlayerScriptMove::Update()
{
    Character* pPlayer = static_cast<Character*>(m_pOwner);
    void* p10b0 = UNK_AT(void*, pPlayer, 0x10b0);
    if (g_15f5110[0x2f4])
        UNK_VCALL(void, p10b0, 0x58, float)(p10b0, 0.2f);
    else
        UNK_VCALL(void, p10b0, 0x98, float)(p10b0, 0.2f);
    BoundFrame& frame = pPlayer->m_boundFrame;
    UNK_AT(float, pPlayer, 0x1070) = _mm_cvtss_f32(UnkV_Splat1(PosWs(frame)));
    void* pCamera = g_158ad80;
    uint64_t params = 0;
    sub_028c780(UNK_AT(U32, m_pOwner, 0x27d4), &pCamera, 0, &params, NULL);
    __m128 lastPos = PosWs(m_frame90);
    if (Dist3(lastPos, PosWs(frame)) > 1.0f) {
        field_84 = sub_0a74fc0()->m_frame;
        m_frame90 = frame;
    }
    if (sub_0a74fc0()->m_frame - (I32)field_84 >= 0x5dd) {
        Unk_Vec4 target = m_20.field_30;
        pPlayer->sub_07cde20(target);
    }
    m_20.sub_0520e70(pPlayer);
    bool facing = true;
    if (m_20.field_50) {
        __m128 fwd = QuatAxisZ(RotWs(frame));
        Unk_14bd578* pTarget = &m_20;   // called through the vtable [V 0x520bdc]
        Unk_Vec4 dir = pTarget->vf_10();
        facing = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(fwd, dir.m))) > 0.95f;
    }
    __m128 pos = PosWs(frame);
    float dist = DistXz(m_20.field_30.m, pos);
    float radius = m_20.field_51 ? 0.05f : 0.5f;
    Unk_ScriptedMoveSlot& slot = UNK_AT(Unk_ScriptedMoveSlot, pPlayer, 0x28d0);
    if ((facing && radius > dist) || slot.m_pMove->vf_20(pPlayer)) {
        slot.m_pMove->vf_48(pPlayer);
        slot.sub_0520390();
        if (!sub_0a7de90(pPlayer))
            sub_04b1590(pPlayer);
    } else {
        void* pCtrl = UNK_AT(void*, pPlayer, 0x1190);
        UNK_VCALL(void, pCtrl, 0xf8, Unk_14bd578*)(pCtrl, &m_20);
        sub_07f9960((U8*)pPlayer + 0x1e30);   // result unused
        sub_04a5c90(pPlayer, true);
        void* p1088 = UNK_AT(void*, pPlayer, 0x1088);
        UNK_VCALL(void, p1088, 0x260, bool)(p1088, true);
    }
    sub_054ca70(this);
}

// @func 0x00520d50
// Slot +0xf0 of the player's move action controller (+0x1190).
void Unk_PlayerScriptMove::vf_40()
{
    void* pCtrl = UNK_AT(void*, m_pOwner, 0x1190);
    UNK_VCALL(void, pCtrl, 0xf0)(pCtrl);
}

// @func 0x00520d70
// Tells the player's move mode whether the player is within field_54 (XZ) of the target.
void Unk_14bd578::vf_00(Character* pPlayer)
{
    __m128 pos = PosWs(pPlayer->m_boundFrame);
    void* pMoveMode = (U8*)pPlayer + 0x2528;
    if (field_54 >= DistXz(pos, field_30.m))
        sub_0472ec0(pMoveMode);
    else
        sub_0472860(pMoveMode);
}

// @func 0x00520e20
Unk_Vec4 Unk_14bd578::vf_08()
{
    return field_10;
}

// @func 0x00520e30
Unk_Vec4 Unk_14bd578::vf_10()
{
    return field_20;
}

// @func 0x00520e40
bool Unk_14bd578::vf_18()
{
    return false;
}

// @func 0x00520e50
Unk_Vec4 Unk_14bd578::vf_20()
{
    return _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
}

// @func 0x00520e60
bool Unk_14bd578::vf_28()
{
    return false;
}

// @func 0x00520e70
// field_20: the facing direction (XZ, unit): the target's forward when within field_54 of the
// target (and field_50), else towards the target; the player's forward when degenerate.
// field_10: the move direction (XZ, unit; zero when degenerate): towards the target, or, when the
// move's vf_50 is true, the expression below built from the target's forward.  Zero when the
// player is within 0.1 of the target (field_51 clear) or, with field_51, nearer than the distance
// sub_0521330 returns.
void Unk_14bd578::sub_0520e70(Character* pPlayer)
{
    bool alt = UNK_AT(Unk_ScriptedMoveSlot, pPlayer, 0x28d0).m_pMove->vf_50(pPlayer);
    sub_04740f0((U8*)pPlayer + 0x2528, false);
    BoundFrame& frame = pPlayer->m_boundFrame;
    Unk_Vec4 targetFwd = QuatAxisZ(field_40.m);
    __m128 pos = PosWs(frame);
    Unk_Vec4 toTarget;
    const Unk_Vec4* pDir = &toTarget;
    if (field_54 >= DistXz(pos, field_30.m) && field_50)
        pDir = &targetFwd;
    toTarget = _mm_sub_ps(field_30.m, pos);
    __m128 flat = _mm_blend_ps(_mm_setzero_ps(), pDir->m, 5);
    __m128 fwd = QuatAxisZ(RotWs(frame));
    field_20 = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), fwd);

    if (!field_51) {
        __m128 p = PosWs(frame);
        if (0.1f > DistXz(field_30.m, p)) {
            field_10 = _mm_setzero_ps();
            return;
        }
    }
    if (alt) {
        __m128 p = PosWs(frame);
        __m128 d = _mm_blend_ps(_mm_sub_ps(field_30.m, p), _mm_setzero_ps(), 0xa);
        __m128 dot = UnkV_Dot3(targetFwd.m, d);
        __m128 dd = UnkV_Dot3(d, d);
        __m128 v = _mm_mul_ps(dot, _mm_mul_ps(_mm_add_ps(d, d), dot));
        v = _mm_sub_ps(_mm_mul_ps(v, UnkV_RecipNR(dd)), _mm_mul_ps(targetFwd.m, dot));
        field_10 = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps());
    } else {
        __m128 p = PosWs(frame);
        __m128 d = _mm_blend_ps(_mm_sub_ps(field_30.m, p), _mm_setzero_ps(), 0xa);
        field_10 = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps());
    }
    if (field_51) {
        __m128 p = PosWs(frame);
        float dist = DistXz(field_30.m, p);
        if (sub_0521330(pPlayer) > dist)
            field_10 = _mm_setzero_ps();
    }
}

// @func 0x00521330
// While the base layer plays state 0x3bbe1bea (or 0x505945f9 past phase 0.2): the XZ length of
// channel 0x76655cc5 of animation 0x32faab26 at phase 1.0; else 0.  (this is not read.)
float Unk_14bd578::sub_0521330(Character* pPlayer)
{
    U32 stateId = sub_09cd8b0(sub_09fad80(sub_07dcc00(pPlayer)));
    float phase = sub_09fbd50(sub_09fad80(sub_07dcc00(pPlayer)))->sub_09e2e50();
    // The original evaluates both halves of the 0x505945f9 test without branching (sete / seta /
    // and); stock clang 3.8.1 short-circuits them.
    if (stateId == 0x3bbe1bea || (stateId == 0x505945f9 && phase > 0.2f)) {
        Unk_9f99e0_Entry* pAnim = sub_09f99e0(sub_07dcc00(pPlayer), 0x32faab26);
        Locator loc;
        if (sub_09dc5f0(pPlayer->vf_2c0(NULL), pAnim, 0x76655cc5, &loc, false, false, 0, 1.0f))
            return DistXz(_mm_setzero_ps(), loc.m_pos.m);
        return 0.0f;
    }
    return 0.0f;
}

// @func 0x00521460 sym=_ZN11Unk_14bd5b8D1Ev
Unk_14bd5b8::~Unk_14bd5b8()
{
}

// @func 0x00521470 sym=_ZN11Unk_14bd5b8D0Ev

// @func 0x00521480
// The frame is not relocated (as in the image).
void Unk_14bd5b8::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    (void)delta;
    (void)lo;
    (void)hi;
}

// @func 0x00521490
Locator Unk_14bd5b8::vf_18()
{
    return m_frame.GetLocatorWs();
}

// @func 0x005214b0
bool Unk_14bd5b8::vf_20(Character* pPlayer)
{
    (void)pPlayer;
    return false;
}

// @func 0x005214c0
void Unk_14bd5b8::vf_40(Character* pPlayer)
{
    (void)pPlayer;
}

// @func 0x005214d0
// Cancels the player's state-script action at +0x1038.
void Unk_14bd5b8::vf_48(Character* pPlayer)
{
    sub_076ec60((Unk_SsAction*)((U8*)pPlayer + 0x1038));
}

// @func 0x005214e0
bool Unk_14bd5b8::vf_50(Character* pPlayer)
{
    (void)pPlayer;
    return false;
}

// @func 0x005214f0 sym=_GLOBAL__sub_I_player_move_scripted.cpp
static void RegisterStates()
{
    sub_001b9a0(&g_15f5460, "Player", "ScriptMove", Unk_PlayerScriptMove::StateFactory,
                StringToStringId("ScriptMove", true), 0);
}
static struct Unk_Init533 { Unk_Init533() { RegisterStates(); } } s_init533;
