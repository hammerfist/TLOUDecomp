// t1ps4/src/game/player/player-climb-action.cpp (TU 557, 0x571870..0x573e64, 29 functions).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-climb-action.cpp'
// (PlayerEdgeClimbAction 0x571aa0, 0x571db0).
// Reconstruction by o55-gply-7 (partial).
//
// What it is (roles [I]): the player's climb move actions.  Two classes derive (through an
// intermediate player move action whose slots live in other TUs: 0x442160, 0x48f270, 0x49ac70,
// 0x442340, 0x442350) from the move action of unk/gamelib-player.h:
//   * vtable 0x14bf068 (address point 0x14bf078, 20 slots): D1 0x571d90, D0 0x571da0, start
//     0x571db0, stop 0x572100, 0x442160, update 0x572160, 0x48f270, 0x572d20, 0x49ac70, 0x442340,
//     relocate 0x572f70, 0x442350, 0x572f80, 0x573010, 0x573210, 0x573220, 0x573230, 0x573240,
//     0x573280, 0x573290 (Unk_14bf078);
//   * vtable 0x14bf118 (address point 0x14bf128): the same with D1 0x5732a0, D0 0x5732b0 and slots
//     15, 16, 18, 19 replaced by 0x5732c0, 0x573470, 0x5734a0, 0x5734b0 (Unk_14bf128, the action
//     built by 'PlayerEdgeClimbAction' [N assert function name, 0x571aa0]).
// The action holds two BoundFrames (+0x40 and +0x180; the first is part of 'm_climbResult'
// [N assert 'IsFinite(m_climbResult.m_dest.GetLocator())'], its edge reference at +0xa0) and
// flag bytes at +0x1fe..+0x203.  Several helpers post a one-byte message block to the player's
// move sequencer (inlined 'AllocMessage()' [N message text]).
//
// The +0x28 and +0x38 overrides bind to the existing free functions at 0x572160 and 0x572d20.
// Both climb vtables use these addresses [V].
//
// Class and member names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // BoundFrame, Locator
#include "unk/process.h"         // sub_0a7f180
#include "unk/game-object.h"     // Character, sub_07dcc00
#include "unk/feature.h"         // Unk_FeatureEdgeRef
#include "unk/anim-layer.h"      // sub_09fa100, sub_09fbd50, sub_09cd010, Unk_AnimOverlays, sub_09fa7a0
#include "unk/startup.h"         // sub_0c84610 (MsgSetThreadChannel), sub_0c84a70
#include "unk/gamelib-player.h"  // Unk_MoveAction, PlayerMoveSequencer
#include "unk/game-player.h"     // g_15f5110, sub_049dc80, sub_04a0f70, sub_04b0050

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((uint8_t*)(p) + (off)))

static const int32_t kClimbMsgId = (int32_t)0xf9cb1aa1;   // message block id [V 0x5718b8, 0x57211a]

// Climb action (vtable 0x14bf068).  Only the members the reconstructed functions touch.
class Unk_14bf078 : public Unk_MoveAction
{
public:
    virtual ~Unk_14bf078();                                                    // 0x571d90 / D0 0x571da0
    virtual void        vf_18(void* pOwner);                                   // 0x572100 stop
    // [V] Address points 0x14bf078 and 0x14bf128 both use the update bodies below.
    void vf_28(void* pOwner) __asm__("_Z11sub_0572160P11Unk_14bf078P9Character");
    void vf_38(void* pOwner) __asm__("_Z11sub_0572d20P11Unk_14bf078P9Character");
    virtual void        sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi);   // 0x572f70 relocate
    virtual void        vf_58();                                               // 0x442350 (other TU)
    virtual bool        vf_60(Character* pPlayer, void* const* pArg);          // 0x572f80
    virtual void        vf_68();                                               // 0x573010 (not reconstructed)
    virtual bool        vf_70();                                               // 0x573210
    virtual bool        vf_78();                                               // 0x573220
    virtual bool        vf_80();                                               // 0x573230
    virtual Locator     vf_88();                                               // 0x573240
    virtual bool        vf_90();                                               // 0x573280
    virtual bool        vf_98();                                               // 0x573290

    void sub_05738b0(Character* pPlayer);   // 0x5738b0
    void sub_0573930(Character* pPlayer);   // 0x573930 (does not read the action)

    uint8_t            pad_30[0x10];
    BoundFrame         m_40;      // +0x040 [V 0x573252] (m_climbResult.m_dest [I])
    Unk_FeatureEdgeRef m_edge;    // +0x0a0 [V 0x5738b7]
    uint8_t            pad_b8[0x44];
    int32_t            field_fc;  // +0x0fc [V 0x572fc5]
    uint8_t            pad_100[0x80];
    BoundFrame         m_180;     // +0x180 [V 0x573258]
    uint8_t            pad_1e0[0x1e];
    bool               field_1fe; // +0x1fe [V]
    bool               field_1ff; // +0x1ff [V] set when vf_60 succeeds; stop keeps the message then
    uint8_t            pad_200[2];
    bool               field_202; // +0x202 [V]
    bool               field_203; // +0x203 [V 0x573470]
};

// Edge climb action (vtable 0x14bf118).
class Unk_14bf128 : public Unk_14bf078
{
public:
    virtual ~Unk_14bf128();         // 0x5732a0 / D0 0x5732b0
    virtual bool vf_78();           // 0x5732c0 (not reconstructed)
    virtual bool vf_80();           // 0x573470
    virtual bool vf_90();           // 0x5734a0
    virtual bool vf_98();           // 0x5734b0
};

// Inlined 'AllocMessage()' of the move sequencer [V 0x571888..0x5718e5]: a block of its message
// heap (+0x68), the peak count (+0x10) raised to the heap's count; NULL with a message on channel 6.
static inline void* Unk_AllocMessage(PlayerMoveSequencer* pSeq)
{
    void* p = pSeq->m_blockHeap.sub_0c648e0();
    // Q14: Compare the two signed counts with strict > so equal counts select the heap value.
    const int64_t used = pSeq->m_blockHeap.field_38;
    const int64_t peak = (int64_t)pSeq->field_10;
    pSeq->field_10 = peak > used ? peak : used;
    if (p == NULL) {
        sub_0c84610(6);
        sub_0c84a70("AllocMessage() - Out of memory in m_messageHeap.\n");
        return NULL;
    }
    return p;
}

// @func 0x00571870
// Caller 0x44d950.  b: posts the climb message block (one byte, true); else drops it.
void sub_0571870(Character* pPlayer, bool b)
{
    PlayerMoveSequencer* pSeq = sub_049dc80(pPlayer);
    if (!b) {
        pSeq->sub_07f4680(kClimbMsgId);
        return;
    }
    bool* pMsg = (bool*)Unk_AllocMessage(pSeq);
    if (pMsg != NULL)
        *pMsg = true;
    pSeq->sub_07f4500(kClimbMsgId, pMsg);
}

// @func 0x00571910
// No callers.  A value per state id (0.7, 0.6, 0.4), 0 for other ids.  Role UNRESOLVED.
float sub_0571910(int32_t id)
{
    // Q14: Compare the state IDs in groups with a common return value.
    if (id == (int32_t)0xf10bfbc6) return 0.7f;
    if (id == (int32_t)0xf63fb454) return 0.7f;
    if (id == (int32_t)0xd2f4bcf2) return 0.7f;
    if (id == (int32_t)0xdee26473) return 0.7f;
    if (id == (int32_t)0x909302b6) return 0.7f;
    if (id == (int32_t)0xfbc169ac) return 0.6f;
    if (id == (int32_t)0xd0110d19) return 0.6f;
    if (id == (int32_t)0x17cba0b3) return 0.6f;
    if (id == (int32_t)0x384db0cf) return 0.6f;
    if (id == (int32_t)0x6585bc31) return 0.6f;
    if (id == (int32_t)0xa5aaf33d) return 0.4f;
    return 0.0f;
}

// @func 0x00571d90 sym=_ZN11Unk_14bf078D2Ev
// @func 0x00571da0 sym=_ZN11Unk_14bf078D0Ev
// Empty in the image (the base destructor is inlined and empty there).
Unk_14bf078::~Unk_14bf078()
{
}

// @func 0x00572100
// Stop: drops the climb message unless field_1ff, and again when the player's current state is
// 0x6a3a8c4c.
void Unk_14bf078::vf_18(void* pOwner)
{
    Character* pPlayer = (Character*)pOwner;
    if (!field_1ff)
        sub_049dc80(pPlayer)->sub_07f4680(kClimbMsgId);
    if (sub_0a7f180(pPlayer, 0x6a3a8c4c))
        sub_049dc80(pPlayer)->sub_07f4680(kClimbMsgId);
}

// @func 0x00572f70
void Unk_14bf078::sub_07f4930(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_MoveAction::sub_07f4930(delta, lo, hi);
}

// @func 0x00572f80
// When byte +0x6d of g_15f5110 is set and field_fc != 1: true (and field_1ff set) when the
// player's anim layer 0x7339d08c accepts the id at (*pArg)+0x54.  The phase of the layer's current
// instance is read and not used, as compiled.
bool Unk_14bf078::vf_60(Character* pPlayer, void* const* pArg)
{
    if (g_15f5110[0x6d] == 0)
        return false;
    Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pPlayer), 0x7339d08c);
    sub_09fbd50(pLayer)->sub_09e2e50();
    if (field_fc == 1)
        return false;
    if (!sub_09cd010(pLayer, UNK_AT(uint32_t, *pArg, 0x54)))
        return false;
    field_1ff = true;
    return true;
}

// @func 0x00573210
bool Unk_14bf078::vf_70()
{
    return field_202;
}

// @func 0x00573220
bool Unk_14bf078::vf_78()
{
    return false;
}

// @func 0x00573230
bool Unk_14bf078::vf_80()
{
    return false;
}

// @func 0x00573240
// World locator of m_40 when field_1fe, else of m_180.
Locator Unk_14bf078::vf_88()
{
    return field_1fe ? m_40.GetLocatorWs() : m_180.GetLocatorWs();
}

// @func 0x00573280
bool Unk_14bf078::vf_90()
{
    return false;
}

// @func 0x00573290
bool Unk_14bf078::vf_98()
{
    return false;
}

// @func 0x005732a0 sym=_ZN11Unk_14bf128D2Ev
// @func 0x005732b0 sym=_ZN11Unk_14bf128D0Ev
Unk_14bf128::~Unk_14bf128()
{
}

// @func 0x00573470
// field_202, and when field_203 is set also field_1fe.
bool Unk_14bf128::vf_80()
{
    if (!field_202)
        return false;
    if (!field_203)
        return true;
    return field_1fe;
}

// @func 0x005734a0
bool Unk_14bf128::vf_90()
{
    return false;
}

// @func 0x005734b0
bool Unk_14bf128::vf_98()
{
    return true;
}

// @func 0x005738b0
// Callers 0x571db0, 0x572160.  With an edge whose flag 0x20 is clear: when the player's overlay
// set 'ledge-ladder' is active, selects the overlay set 'ledge-grab' (strings [N]).  The result of
// sub_09fa7a0 is not used, as compiled.
void Unk_14bf078::sub_05738b0(Character* pPlayer)
{
    if (m_edge.m_pSrcEdge == NULL)
        return;
    if (m_edge.GetFlags() & 0x20)
        return;
    Unk_AnimOverlays* pOverlays = UNK_AT(Unk_AnimOverlays*, sub_07dcc00(pPlayer), 0x48);
    sub_09fa7a0(sub_07dcc00(pPlayer));
    if (pOverlays->IsOverlaySet(sub_04b0050("ledge-ladder")))
        pOverlays->sub_09ee180(sub_04b0050("ledge-grab"), false);
}

// @func 0x00573930
// Caller 0x572160.  When the player's current state on layer 0x7339d08c is 0xe34d43a4,
// 0x029a1195 or 0x4d5c14b0: clears byte +0xd8 of the object that the player's +0x10a0 object
// returns from slot 0x1d8 for (1 - slot 0x1c8).  Otherwise posts message 0x40550020 (one byte,
// false).
void Unk_14bf078::sub_0573930(Character* pPlayer)
{
    uint32_t state = UNK_AT(uint32_t, sub_04a0f70(pPlayer), 0xc);
    if (state == 0xe34d43a4 || state == 0x029a1195 || state == 0x4d5c14b0) {
        void* pObj = UNK_AT(void*, pPlayer, 0x10a0);
        uint8_t* p = UNK_VCALL(uint8_t*, pObj, 0x1d8, int32_t)(pObj, 1 - UNK_VCALL(int32_t, pObj, 0x1c8)(pObj));
        p[0xd8] = 0;
        return;
    }
    PlayerMoveSequencer* pSeq = sub_049dc80(pPlayer);
    bool* pMsg = (bool*)Unk_AllocMessage(pSeq);
    if (pMsg != NULL)
        *pMsg = false;
    pSeq->sub_07f4500(0x40550020, pMsg);
}

// TU 557 continuation. [V] Unresolved members fit inside the ranges left
// opaque above. The two vf_68 / vf_78 symbols take a player in rsi.
#include "unk/assert.h"
#include "unk/ndlib-io.h"
#include <math.h>

void* operator new(size_t);
void* operator new(size_t, void*);
Character* GetPlayer(int);
Unk_JoypadVec2 sub_07be450(Unk_PlayerJoypad*, U32);
void sub_0449b40(const Unk_FeatureEdgeRef*);
void sub_044d050(Character*, const BoundFrame&);
void* sub_0aa82a0(U32);
bool sub_0aad640(const void*,float*,float*,const Unk_Vec4*);
void sub_0c84640(const char*,...);
extern void *vt_014bf118[], *vt_014bf068[];

using Climb = Unk_14bf078;
namespace {
constexpr char climbFile[] = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-climb-action.cpp";
using Vec = __m128;
const Vec up = {0,1,0,0};
float dot(Vec a, Vec b) { return UnkV_Dot3(a,b)[0]; }
Vec cross(Vec a, Vec b) { return Vec{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0],0}; }
Vec rotate(Vec q, Vec v)
{
    Vec t = cross(q,v);
    return v+_mm_set1_ps(2)*(t*_mm_set1_ps(q[3])+cross(q,t));
}
Vec product(Vec a, Vec b)
{
    Vec q = a*_mm_set1_ps(b[3])+b*_mm_set1_ps(a[3])+cross(a,b);
    q[3] = a[3]*b[3]-dot(a,b);
    return q;
}
Vec stick(Character* p,Vec fallback)
{
    auto input = sub_07be450((Unk_PlayerJoypad*)((U8*)p+0x1cb0),0);
    Vec v = {input.x,input.y,0,0};
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback);
}
bool finiteLocator(Locator loc)
{
    for (int i=0; i<4; ++i)
        if (!__builtin_isfinite(loc.m_pos.m[i]) || !__builtin_isfinite(loc.m_rot.m[i])) return false;
    return true;
}
float clamp(float x) { return __builtin_fminf(1,__builtin_fmaxf(0,x)); }
Unk_AnimStateLayer* climbLayer(Character* p) { return sub_09fa100(sub_07dcc00(p),0x7339d08c); }
float& playback(Character* p) { return UNK_AT(float,sub_09fa7b0(sub_07dcc00(p)),0x90); }
void* hands(Character* p) { return UNK_AT(void*,p,0x10a0); }
int active(void* obj) { return UNK_VCALL(int,obj,0x1c8)(obj); }
void* hand(void* obj,int i) { return UNK_VCALL(void*,obj,0x1d8,int)(obj,i); }
void bindEdge(void* dest, const Unk_FeatureEdgeRef& ref)
{
    ((Unk_FeatureEdgeRef*)dest)->sub_06eba20(ref.m_handle.ToBody(),ref.m_pSrcEdge);
}
Unk_FeatureEdgeRef& initial(Climb* p) { return UNK_AT(Unk_FeatureEdgeRef,p,0x100); }
BoundFrame& reference(Climb* p) { return UNK_AT(BoundFrame,p,0x120); }
void* settings(Climb* p) { return UNK_AT(void*,p,0x30); }
AnimAction& action(Climb* p) { return UNK_AT(AnimAction,p,0xe0); }
template<class T> void post(Character* player,U32 id,T value)
{
    auto seq = sub_049dc80(player);
    auto block = (T*)Unk_AllocMessage(seq);
    if (block) *block = value;
    seq->sub_07f4500(id,block);
}
}

// @func 0x00571aa0
void PlayerEdgeClimbAction(Climb* p, U32 index, const Unk_FeatureEdgeRef* src, const void* result, bool abortable)
{
    new (p) Unk_MoveAction;
    p->m_state = 0;
    p->m_id = -1;
    p->m_flags = 0;
    p->m_pOwner = nullptr;
    UNK_AT(void**,p,0) = vt_014bf118+2;
    UNK_AT(void*,p,0x30) = UNK_AT(void*,result,0);
    auto& dest = UNK_AT(BoundFrame,result,0x10);
    new (&p->m_40) BoundFrame(dest);
    new (&p->m_edge) Unk_FeatureEdgeRef(UNK_AT(Unk_FeatureEdgeRef,result,0x70));
    UNK_AT(Vec,p,0xc0) = UNK_AT(Vec,result,0x90);
    UNK_AT(Vec,p,0xd0) = UNK_AT(Vec,result,0xa0);
    new (&action(p)) AnimAction;
    new (&initial(p)) Unk_FeatureEdgeRef(*src);
    new (&reference(p)) BoundFrame;
    new (&p->m_180) BoundFrame;
    UNK_AT(float,p,0x1f4) = 1;
    p->field_1ff = false;
    UNK_AT(bool,p,0x200) = false;
    UNK_AT(bool,p,0x201) = true;
    p->field_202 = abortable;
    p->field_203 = false;
    RECON_ASSERT(finiteLocator(dest.GetLocatorWs()),"IsFinite(climbResult.m_dest.GetLocator())",climbFile,"PlayerEdgeClimbAction",88);
    Vec pos = dest.GetLocatorWs().m_pos.m;
    RECON_ASSERT(sqrtf(dot(pos,pos))<100000.f,"Length(Vector(climbResult.m_dest.GetLocator().GetTranslation().GetVec4())) < 100000.0f",climbFile,"PlayerEdgeClimbAction",89);
    UNK_AT(U16,p,0x1fc) = 0;
    p->field_1fe = false;
    UNK_AT(Vec,p,0x1e0) = stick(GetPlayer(index),_mm_setzero_ps());
}

// @func 0x005719b0
Unk_MoveAction* sub_05719b0(U32 index, const Unk_FeatureEdgeRef* edge, const void* result, bool flag)
{
    bool abortable = sub_0a7f180(sub_04ab0c0(index),0xd69dcc37) && flag;
    bool useEdge = sub_0a7f180(sub_04ab0c0(index),0xd69dcc37);
    auto p = (Climb*)operator new(0x210);
    auto copy = *edge;
    PlayerEdgeClimbAction(p,index,&copy,result,abortable);
    if (!useEdge) UNK_AT(void**,p,0) = vt_014bf068+2;
    return p;
}

// @func 0x005734c0
void sub_05734c0(Climb* p, Character* player)
{
    auto layer = climbLayer(player);
    auto obj = hands(player);
    int index;
    if (sub_09cd870(layer)) {
        switch (UNK_AT(U32,settings(p),0x54)) {
        case 0x981188ee: case 0x9cdf301a: case 0x9d9e8e87:
        case 0xa3f12d18: case 0xb9558621: case 0xc3306832:
        case 0xc7fed0c6: case 0x32a38daa: case 0x355f7872:
        case 0x366d355e: case 0x7dd273cc: case 0x599d77b5: index = 1; break;
        default: index = 0; break;
        }
    } else index = 1-active(obj);
    UNK_VCALL(void,obj,0x1d0,int)(obj,index);
    obj = hands(player);
    void* a = hand(obj,active(obj));
    if (sub_09cd870(layer)) {
        UNK_AT(BoundFrame,a,0) = p->m_180;
        UNK_AT(BoundFrame,a,0x60) = p->m_180;
        bindEdge((U8*)a+0xc0,initial(p));
    }
    UNK_AT(bool,a,0xd8) = p->vf_90();
    obj = hands(player);
    void* b = hand(obj,1-active(obj));
    UNK_AT(BoundFrame,b,0) = p->m_180;
    UNK_AT(BoundFrame,b,0x60) = reference(p);
    bindEdge((U8*)b+0xc0,initial(p));
    UNK_AT(bool,b,0xd8) = p->vf_98();
    post(player,active(hands(player)) ? 0x838bff5d : 0xd19f7bec,0);
    post(player,0xbb835e5b,1.f);
    post(player,0x40550020,false);
}

static bool requestClimb(Climb* p, Character* player)
{
    if (!action(p).Request(sub_07dcc00(player),UNK_AT(U32,settings(p),0x54),0,&reference(p),-1.f)) return false;
    sub_05734c0(p,player);
    climbLayer(player);
    UNK_AT(bool,p,0x1fd) = true;
    playback(player) = UNK_AT(float,p,0x1f4);
    p->sub_05738b0(player);
    return true;
}

// @func 0x00571db0
void sub_0571db0(Climb* p, Character* player)
{
    UNK_AT(U16,p,0x1fc) = 0;
    RECON_ASSERT(finiteLocator(p->m_40.GetLocatorWs()),"IsFinite(m_climbResult.m_dest.GetLocator())",climbFile,"Start",110);
    Locator old;
    sub_09ce590(sub_09fad80(sub_07dcc00(player)),&old);
    climbLayer(player);
    auto& ref = reference(p);
    ref = p->m_40;
    auto cfg = settings(p);
    auto origin = sub_044cfb0(player)->GetLocatorWs();
    Vec offset = UNK_AT(Vec,cfg,0);
    auto q = sub_0c6e230(_mm_setzero_ps()-UNK_AT(Vec,cfg,0x20),up,true);
    ref.SetLocatorWs(Locator(origin.m_pos.m+rotate(origin.m_rot.m,offset),product(origin.m_rot.m,q.m)));
    p->m_180 = *sub_044cfb0(player);
    p->m_180.GetLocatorWs();
    ref.GetLocatorWs();
    p->m_180.GetLocatorWs();
    p->m_40.GetLocatorWs();
    UNK_AT(float,p,0x1f4) = 1;
    action(p).Reset();
    if (!requestClimb(p,player)) p->m_state = 3;
    UNK_AT(float,p,0x1f8) = -1;
    UNK_AT(bool,p,0x201) = false;
}


void sub_0573010(Climb*,Character*) __asm__("_ZN11Unk_14bf0785vf_68Ev");
// @func 0x00573010 sym=_ZN11Unk_14bf0785vf_68Ev
void sub_0573010(Climb* p, Character* player)
{
    if (p->field_1fe) sub_044d000(player,p->m_edge,p->m_40.GetLocatorWs());
    else sub_044d000(player,initial(p),p->m_180.GetLocatorWs());
    sub_0571870(player,false);
    sub_09ce110(sub_09fad80(sub_07dcc00(player)),2);
    BoundFrame frame = *sub_044cfb0(player);
    if (sub_09cd890(sub_09fad80(sub_07dcc00(player))) != 0x2113723f) {
        Unk_AnimFadeParams fade;
        fade.m_a0 = 0;
        fade.m_a4 = fade.m_a8 = .15f;
        fade.m_c8 = 1;
        fade.m_mode = 0;
        fade.m_apRef = frame;
        fade.m_hasApRef = 1;
        sub_09cd0d0(sub_09fad80(sub_07dcc00(player)),0x2113723f,&fade);
    }
    p->m_state = 3;
}

bool sub_05732c0(Climb*,Character*) __asm__("_ZN11Unk_14bf1285vf_78Ev");
// @func 0x005732c0 sym=_ZN11Unk_14bf1285vf_78Ev
bool sub_05732c0(Climb* p,Character* player)
{
    U32 kind = UNK_AT(U32,settings(p),0x58);
    if (kind != 1 && kind != 2) return false;
    for (int i=0;i<2;++i) {
        auto obj = hands(player);
        auto& candidate = UNK_AT(Unk_FeatureEdgeRef,hand(obj,i),0xc0);
        auto& held = UNK_AT(Unk_FeatureEdgeRef,obj,0x128);
        Unk_Vec4 normal = up;
        if (UNK_AT(U32,g_15f5110,0x110) && held.sub_06ecf50()) normal = held.GetTopNormal();
        if (!candidate.sub_06ecd90(normal,_mm_set1_ps(.707f)) &&
            UNK_AT(bool,hand(hands(player),i),0xd8)) return true;
    }
    return false;
}

// @func 0x00572d20
void sub_0572d20(Climb* p,Character* player)
{
    auto layer = climbLayer(player);
    if (UNK_AT(bool,p,0x1fc) && sub_09cd870(layer)) {
        sub_0571870(player,false);
        if (p->m_edge.m_pSrcEdge) sub_044d000(player,p->m_edge,p->m_40.GetLocatorWs());
        if (playback(player)<0) {
            sub_044d000(player,initial(p),p->m_180.GetLocatorWs());
            UpdateCurrentApReference(layer,p->m_180);
        }
        p->m_state = 3;
    }
    auto obj = (NdGameObject*)player;
    auto& frame = UNK_AT(BoundFrame,player,0xd0);
    obj->sub_07cde20(frame.GetLocatorWs().m_pos.m+UNK_AT(Vec,player,0x1ea0));
    Vec q = product(frame.GetLocatorWs().m_rot.m,UNK_AT(Vec,player,0x1eb0));
    obj->sub_07cded0(q/_mm_set1_ps(sqrtf(dot(q,q)+q[3]*q[3])));
}

// @func 0x00573a00
void sub_0573a00(Climb* p, Character* player)
{
    if (!g_15f5110[0x1dc] || !p->field_202) {
        if (p->field_1fe) playback(player) = UNK_AT(float,p,0x1f4);
        return;
    }
    auto layer = climbLayer(player);
    Vec input = stick(player,Vec{0,0,1,0});
    auto& old = UNK_AT(Vec,p,0x1e0);
    if (dot(old,input)>=.707f) return;
    old = _mm_setzero_ps();
    float x1,y1,x2,y2;
    auto a = p->m_180.GetLocatorWs();
    if (!sub_0aad640(sub_0aa82a0(0),&x1,&y1,&a.m_pos)) return;
    auto b = p->m_40.GetLocatorWs();
    if (!sub_0aad640(sub_0aa82a0(0),&x2,&y2,&b.m_pos)) return;
    Vec delta = {x2-x1,y2-y1,0,0};
    float score = dot(UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),up),input);
    sub_0c84610(2);
    sub_0c84640("abort ssDot: %1.2f\n",score);
    float target;
    if ((score<-.75f || (sub_09fbd50(layer)->sub_09e2e50()<.6f && score<=-.5f)) &&
        !p->field_1fe && sub_09ccfd0(layer,0xaff4dda1)) {
        if (playback(player)<0) {
            sub_09ce110(layer,2);
            sub_09cd8e0(layer,0xaff4dda1,&p->m_180,-1.f);
            UNK_AT(bool,p,0x200) = true;
        }
        target = -UNK_AT(float,p,0x1f4);
    } else {
        if (!sub_09ccfd0(layer,0xaff4dda1)) return;
        target = UNK_AT(float,p,0x1f4);
    }
    float step = __builtin_fmaxf(0,20*GetProcessDeltaTime());
    float& value = playback(player);
    value += __builtin_fminf(step,__builtin_fmaxf(-step,target-value));
}

namespace {
Locator blendClimb(const Locator& a,const Locator& b,float w)
{
    Vec t = _mm_set1_ps(w);
    return Locator(a.m_pos.m+(b.m_pos.m-a.m_pos.m)*t,sub_0cd19b0(a.m_rot,b.m_rot,t).m);
}

Vec horizontal(Vec v)
{
    v[1] = v[3] = 0;
    return v;
}

void turnClimb(Climb* p,BoundFrame& blended)
{
    Vec offset = horizontal(UNK_AT(Vec,settings(p),0));
    if (UNK_AT(float,settings(p),0x28)<=-.5f && sqrtf(dot(offset,offset))<=.01f) return;
    Vec start = p->m_180.GetLocatorWs().m_pos.m;
    Vec a = horizontal(reference(p).GetLocatorWs().m_pos.m-start);
    Vec b = horizontal(blended.GetLocatorWs().m_pos.m-start);
    a /= _mm_set1_ps(sqrtf(dot(a,a)));
    b /= _mm_set1_ps(sqrtf(dot(b,b)));
    Vec rot = reference(p).GetLocatorWs().m_rot.m;
    float cosine = dot(a,b);
    Vec q = {0,0,0,1};
    if (cosine<.999999f) {
        Vec axis = cross(a,b);
        float length = sqrtf(dot(axis,axis));
        if (length>1e-5f) {
            q = axis*_mm_set1_ps(sqrtf(__builtin_fmaxf(0,(1-cosine)*.5f))/length);
            q[3] = sqrtf(__builtin_fmaxf(0,(1+cosine)*.5f));
        } else if (cosine<0) q = up;
    }
    blended.sub_0a7c0a0(product(rot,q));
}
}

// @func 0x00572160
void sub_0572160(Climb* p,Character* player)
{
    p->sub_05738b0(player);
    p->sub_0573930(player);
    if ((p->m_state|1)==3) return;
    auto layer = climbLayer(player);
    if (!UNK_AT(bool,p,0x1fd)) {
        requestClimb(p,player);
        return;
    }
    action(p).Update(sub_07dcc00(player));
    auto& started = UNK_AT(bool,p,0x1fc);
    auto& id = UNK_AT(U32,p,0x1f0);
    if (!started) {
        if (p->field_fc==0) {
            action(p).Request(sub_07dcc00(player),UNK_AT(U32,settings(p),0x54),0,nullptr,-1);
        } else if (p->field_fc!=1) {
            id = sub_09cd890(layer);
            started = true;
            auto obj = hands(player);
            auto anim = UNK_AT(U32,sub_09fbd50(layer),0x164);
            bool side = active(hands(player))==1;
            UNK_VCALL(void,obj,0x1e8,U32,bool,const BoundFrame&)(obj,anim,side,sub_09fbd50(layer)->sub_09e2d40());
            if (p->m_edge.m_pSrcEdge) {
                sub_044d000(player,p->m_edge,p->m_40.GetLocatorWs());
                if (!initial(p).m_pSrcEdge) {
                    bindEdge((U8*)player+0x24f0,p->m_edge);
                    UNK_AT(Vec,player,0x2510) = UNK_AT(Vec,p,0xc0);
                    UNK_AT(BoundFrame,player,0x2490) = *sub_044cfb0(player);
                }
            }
        }
    }
    if (started && !p->field_1fe) {
        if (sub_09cd890(layer)!=id) {
            UpdateCurrentApReference(layer,p->m_40);
            p->field_1fe = true;
            sub_0571870(player,true);
            auto obj = hands(player);
            void* a = hand(obj,active(obj));
            UNK_AT(BoundFrame,a,0) = p->m_40;
            UNK_AT(BoundFrame,a,0x60) = p->m_40;
            bindEdge((U8*)a+0xc0,p->m_edge);
            UNK_AT(bool,a,0xd8) = true;
            obj = hands(player);
            UNK_AT(bool,hand(obj,1-active(obj)),0xd8) = false;
            auto previous = initial(p);
            sub_0449b40(&previous);
        } else {
            float& cutoff = UNK_AT(float,p,0x1f8);
            if (cutoff<0) cutoff = sub_0571910(UNK_AT(int32_t,sub_04a0f70(player),0xc));
            sub_0571870(player,true);
            BoundFrame blended = p->m_40;
            float phase = sub_09fbd50(layer)->sub_09e2e50();
            float half = __builtin_fminf(1,phase*2);
            float t = cutoff>0 ? clamp((phase-cutoff)/(1-cutoff)) : half;
            float w = t*t*(3-2*t);
            auto first = reference(p).GetLocatorWs();
            auto last = p->m_40.GetLocatorWs();
            blended.SetLocatorWs(blendClimb(first,last,w));
            if (UNK_AT(bool,p,0x201)) turnClimb(p,blended);
            UpdateCurrentApReference(layer,blended);
            auto edge = p->m_edge.m_pSrcEdge ? p->m_edge : initial(p);
            first = p->m_180.GetLocatorWs();
            last = p->m_40.GetLocatorWs();
            BoundFrame frame(blendClimb(first,last,w),p->m_40);
            if (half>.95f) sub_044d000(player,edge,p->m_40.GetLocatorWs());
            else sub_044d000(player,initial(p),p->m_180.GetLocatorWs());
            sub_044d050(player,frame);
        }
    }
    sub_0573a00(p,player);
}
