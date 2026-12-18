// t1ps4/src/game/ai/npc-speech-controller.cpp (TU 98, 0x8ee10..0x8f35c, 7 functions).
// Reconstruction by opus55-speech-1.  Path from the assert strings.
//
// A speech controller owned by an NPC: a 0x338-byte object built by sub_0092e60
// (game-character.cpp, stored at character +0xaf8).  It derives from a vox speaker
// class of shared/src/common/audio/vox.cpp (TU 16; inlined base constructor 0x26640,
// base destructor 0x26b40) and adds one member, a handle to the owning nav character
// at +0x328.  Vtable 0x147e270 (address point 0x147e280); overrides slots 0x150,
// 0x160, 0x168 and 0x170, every other slot is the base's.
//
// The overrides drive the character's mouth: slot 0x160 plays animation `anim` on the
// animation layer 0x5a3d445e, slot 0x168 fades that layer out over 0.2 s, slot 0x170
// returns the character's name from its CharacterSnapshot.
//
// Names with image evidence: Init (assert function name, expression 'pNavChar'),
// ConversationHandle (destructor 0x6fcbc0, string-evidence in the DB).  Class names
// are placeholders: Unk_NpcSpeechController is INFERRED from the file name, the vox
// base class name is UNRESOLVED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/process.h"

// 0x9f5120 (tu_1111), as declared in unk/anim-layer.h.
class AnimLayer;
void sub_09f5120(AnimLayer* pLayer, float target, float time, uint8_t mode);

#define NPC_SPEECH_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/npc-speech-controller.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

// ---------------------------------------------------------------------------
// External functions (signatures from the call sites; roles [I]).
// ---------------------------------------------------------------------------
void* sub_09f9d20(void* pAnimControl, StringId32 layer);   // find layer (as character-lip-sync.cpp)
void* sub_09fa9e0(void* pAnimControl, StringId32 layer);   // find layer, second variant (as character.cpp)
Unk_TypeRecord* sub_07c27b0();                             // &g_1645630 "CharacterSnapshot" (character.cpp)
void* sub_07dcc00(Process* pObj);                          // anim control (as gamelib-script.h)

// Play parameters of sub_09e1050 (same layout as character-lip-sync.cpp, which builds it field by field; 0x90 bytes). [V offsets]
struct Unk_SimplePlayParams
{
    // Inline default constructor (store order in sub_008eec0 follows member order).
    Unk_SimplePlayParams()
        : field_00(2), m_startPhase(0.0f), m_fadeIn(0.0f), m_speed(1.0f), field_10(1.0f),
          m_loopForced(0), field_15(0), field_16(0), m_loop(0), m_userApRef(0), field_19(0),
          field_1a(0), m_startMode(0), field_84(0.3f), field_88(2), field_89(0)
    {
    }

    U8         field_00;      // +0x00 2
    U8         pad_01[3];
    float      m_startPhase;  // +0x04
    float      m_fadeIn;      // +0x08
    float      m_speed;       // +0x0c
    float      field_10;      // +0x10
    U8         m_loopForced;  // +0x14
    U8         field_15;      // +0x15
    U8         field_16;
    U8         m_loop;        // +0x17
    U8         m_userApRef;   // +0x18
    U8         field_19;      // +0x19
    U8         field_1a;      // +0x1a
    U8         pad_1b[5];
    BoundFrame m_apRef;       // +0x20
    I32        m_startMode;   // +0x80
    float      field_84;      // +0x84 0.3
    U8         field_88;      // +0x88 2
    U8         field_89;
    U8         pad_8a[6];
};
bool sub_09e1050(void* pLayer, StringId32 animId, const Unk_SimplePlayParams* pParams);

// gamelib/audio/conversation.cpp (TU 723).  16 bytes; zeroed when constructed.
class ConversationHandle
{
public:
    ConversationHandle() : field_00(0), field_08(0) {}
    ~ConversationHandle();                                          // 0x6fcbc0 [N]
    ConversationHandle& operator=(const ConversationHandle& other);  // 0x6fc9b0 [I] (16 callers)

    U64 field_00;   // +0x00 [V]
    U32 field_08;   // +0x08 [V]
};

// Request passed to the vox base's slot 0x150 (0x48 bytes, layout from the inlined
// default constructor and assignment in sub_008f190). [V offsets] [I role]
struct Unk_VoxRequest
{
    Unk_VoxRequest()
        : field_00(0), field_08(0), field_20(0), field_28(0), field_30(3.4028235e38f),
          field_34(3.4028235e38f), m_flags(0xffffffff), field_3c(0xffffffff), field_40(0)
    {
    }

    U64                field_00;   // +0x00
    U32                field_08;   // +0x08
    ConversationHandle m_conv;     // +0x10
    U64                field_20;   // +0x20
    U64                field_28;   // +0x28
    float              field_30;   // +0x30 FLT_MAX
    float              field_34;   // +0x34 FLT_MAX
    U32                m_flags;    // +0x38 -1; masked with 0x17000 for nav characters
    U32                field_3c;   // +0x3c -1
    U8                 field_40;   // +0x40
};

// Vox speaker base class (common/audio/vox.cpp, TU 16).  0x328 bytes.  Only the slots
// this TU overrides or calls are named; the base bodies are listed for reference.
class Unk_VoxSpeaker
{
public:
    Unk_VoxSpeaker();                                // 0x26640
    virtual ~Unk_VoxSpeaker();                       // 0x26b40
    virtual void vf_10();                            // 0x26990
    virtual void vf_18();                            // 0x26bd0
    virtual void vf_20();                            // 0x26d90
    virtual void vf_28(Unk_ProcessHandle hOwner, U32 arg);   // 0x28ba0 (Init's tail call) [I]
    virtual void vf_30();  virtual void vf_38();  virtual void vf_40();  virtual void vf_48();
    virtual void vf_50();  virtual void vf_58();  virtual void vf_60();  virtual void vf_68();
    virtual void vf_70();  virtual void vf_78();  virtual void vf_80();  virtual void vf_88();
    virtual void vf_90();  virtual void vf_98();  virtual void vf_a0();  virtual void vf_a8();
    virtual void vf_b0();  virtual void vf_b8();  virtual void vf_c0();  virtual void vf_c8();
    virtual void vf_d0();  virtual void vf_d8();  virtual void vf_e0();  virtual void vf_e8();
    virtual void vf_f0();  virtual void vf_f8();  virtual void vf_100(); virtual void vf_108();
    virtual void vf_110(); virtual void vf_118(); virtual void vf_120(); virtual void vf_128();
    virtual void vf_130(); virtual void vf_138(); virtual void vf_140(); virtual void vf_148();
    virtual bool vf_150(U32 id, bool b1, bool b2, void* p, const Unk_VoxRequest* pReq, U64 arg);  // 0x29a30
    virtual void vf_158();                           // 0x27700
    virtual bool vf_160(StringId32 anim);            // base body UNRESOLVED (overridden here)
    virtual void vf_168();
    virtual const char* vf_170();

    U8 pad_08[0x328 - 8];
};

class Unk_NpcSpeechController : public Unk_VoxSpeaker
{
public:
    virtual ~Unk_NpcSpeechController();
    virtual bool vf_150(U32 id, bool b1, bool b2, void* p, const Unk_VoxRequest* pReq, U64 arg);
    virtual bool vf_160(StringId32 anim);
    virtual void vf_168();
    virtual const char* vf_170();

    void Init(Process* pNavChar, U32 arg);

    Unk_ProcessHandle m_hNavChar;   // +0x328 [V]
};

static inline Unk_ProcessHandle Unk_HandleOf(Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    return h;
}

// Handle lookup without the access hooks (inlined in vf_170).  INFERRED helper.
static inline Process* Unk_ProcessFromHandleNoCheck(Unk_ProcessHandleRec* pRec, U32 id)
{
    if (pRec == NULL || id == 0)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return NULL;
    return p;
}

// ===========================================================================

// @func 0x0008ee10
// Name: Init [string-evidence: assert function name, expression 'pNavChar' (line 0x22)].
// Called once by sub_0092e60 right after construction (arg 0).
void Unk_NpcSpeechController::Init(Process* pNavChar, U32 arg)
{
    RECON_ASSERT(pNavChar, "pNavChar", NPC_SPEECH_FILE, "Init", 0x22);
    Unk_ProcessHandle h = Unk_HandleOf(pNavChar);
    m_hNavChar.m_pRec = h.m_pRec;
    m_hNavChar.m_id = h.m_id;
    vf_28(Unk_HandleOf(pNavChar), arg);
}

// @func 0x0008eec0
// Slot 0x160: play `anim` on the character's layer 0x5a3d445e at full weight (fade-in
// 0.1 s).  False without a character, anim control or layer.
bool Unk_NpcSpeechController::vf_160(StringId32 anim)
{
    Process* pNavChar = Unk_ProcessFromHandle(m_hNavChar);
    if (pNavChar == NULL)
        return false;
    if (sub_07dcc00(pNavChar) == NULL)
        return false;
    void* pLayer = sub_09f9d20(sub_07dcc00(pNavChar), 0x5a3d445e);
    if (pLayer == NULL)
        return false;
    sub_09f5120((AnimLayer*)pLayer, 1.0f, 0.0f, true);
    Unk_SimplePlayParams params;
    params.m_fadeIn = 0.1f;
    sub_09e1050(pLayer, anim, &params);
    return true;
}

// @func 0x0008f030
// Slot 0x168: fade the layer 0x5a3d445e out over 0.2 s.
void Unk_NpcSpeechController::vf_168()
{
    Process* pNavChar = Unk_ProcessFromHandle(m_hNavChar);
    if (pNavChar == NULL)
        return;
    if (sub_07dcc00(pNavChar) == NULL)
        return;
    void* pLayer = sub_09fa9e0(sub_07dcc00(pNavChar), 0x5a3d445e);
    if (pLayer == NULL)
        return;
    sub_09f5120((AnimLayer*)pLayer, 0.0f, 0.2f, true);
}

// @func 0x0008f100
// Slot 0x170: the character's name from its CharacterSnapshot (snapshot +0x2c), or
// "unknown".  sub_0a73a90 requires a refreshed snapshot.
const char* Unk_NpcSpeechController::vf_170()
{
    const char* name = "unknown";
    Process* pNavChar = Unk_ProcessFromHandleNoCheck(m_hNavChar.m_pRec, m_hNavChar.m_id);
    if (pNavChar && pNavChar->field_80 && sub_0a73a90((ProcessSnapshot*)pNavChar->field_80)) {
        U64 index = *(const U32*)((const U8*)sub_07c27b0() + 0x14);
        ProcessSnapshot* pSnap = (ProcessSnapshot*)pNavChar->field_80;
        if (pSnap && (*(const U64*)((const U8*)pSnap->m_pTypeRecord + 0x20 + ((index >> 3) & 0x1ffffff8)) & (1ull << index)))
            name = pSnap->field_2c;
    }
    return name;
}

// @func 0x0008f190
// Slot 0x150: for a speaking request (b1), pass a copy of the request whose flags are
// masked with 0x17000 when the character's slot 0x6c0 allows it (INFERRED role), then
// defer to the base.  vf_170 is called first and its result dropped (probably a
// compiled-out debug print).
bool Unk_NpcSpeechController::vf_150(U32 id, bool b1, bool b2, void* p, const Unk_VoxRequest* pReq, U64 arg)
{
    Unk_VoxRequest req;
    if (b1) {
        vf_170();
        Process* pNavChar = Unk_ProcessFromHandle(m_hNavChar);
        if (pNavChar && UNK_VCALL(bool, pNavChar, 0x6c0)(pNavChar)) {
            if (pReq)
                req = *pReq;
            req.m_flags &= 0x17000;
            pReq = &req;
        }
    }
    return Unk_VoxSpeaker::vf_150(id, b1, b2, p, pReq, arg);
}

// @func 0x0008f330 sym=_ZN23Unk_NpcSpeechControllerD2Ev
Unk_NpcSpeechController::~Unk_NpcSpeechController()
{
}

// @func 0x0008f340 sym=_ZN23Unk_NpcSpeechControllerD0Ev
