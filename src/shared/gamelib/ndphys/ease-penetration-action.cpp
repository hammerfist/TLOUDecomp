// shared/src/gamelib/ndphys/ease-penetration-action.cpp (TU 924, 0x8e9440..0x8e96c1, 8 functions).
// Reconstruction by opus55-nav-1.  Path from the error-report strings.
//
// A physics action attached to one rigid body (vtable vt_14e7830, address point +0x10).  On
// creation it saves a float of the body (+0x88) and multiplies it by 6; each step it blends
// the value back towards the saved one over m_duration seconds and then removes itself from
// the world.  The destructor restores the saved value.  The INFERRED reading is that this
// eases a body out of penetration by temporarily scaling a contact parameter.
//
// The base class is the physics library's single-entity action (constructor sub_0f58940,
// destructor sub_0f58a50; library code, not reconstructed).  The error reports follow the
// library's error-macro shape: a 0x200-byte message stream (sub_0e2c280 / sub_0e2e430 /
// sub_0e2e2d0) passed to the error handler singleton g_1c06a18 (slot +0x20, type 3), with a
// breakpoint when it returns non-zero.  Objects are freed through the per-thread memory
// router (tls_m018, heap allocator at +0x58, slot +0x18 with the 16-bit size at +0x08).
//
// No names with image evidence; class and slots are placeholders.
#include <stddef.h>
#include <stdint.h>

typedef uint8_t  U8;
typedef uint16_t U16;
typedef int32_t  I32;
typedef uint64_t U64;

#define EASE_PENETRATION_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/ease-penetration-action.cpp"

// ---- physics library interface (roles [I]) -------------------------------------------------

struct Unk_RigidBody;   // +0x10 world, +0x88 the eased float

struct Unk_StepInfo
{
    U8    pad_00[8];
    float m_deltaTime;    // +0x08
};

class Unk_HeapAllocator
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void BlockFree(void* p, I32 size);   // slot +0x18
};

struct Unk_MemoryRouter
{
    U8                 pad_00[0x58];
    Unk_HeapAllocator* m_pHeap;   // +0x58
};
extern __thread Unk_MemoryRouter* tls_m018;   // tp-0x18, offset slot 0x1513288

class Unk_ErrorHandler
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18();
    virtual I32  Message(I32 type, I32 id, const char* desc, const char* file, I32 line);   // +0x20
};
extern Unk_ErrorHandler* g_1c06a18;

struct Unk_ErrStream
{
    U8 pad_00[0x18];
    Unk_ErrStream(char* buf, I32 size);   // sub_0e2c280
    ~Unk_ErrStream();                     // sub_0e2e2d0
};
Unk_ErrStream& sub_0e2e430(Unk_ErrStream& s, const char* str);   // operator<<

#define RECON_HK_ERROR(text, line)                                                        \
    do {                                                                                  \
        char buf_[0x200];                                                                 \
        Unk_ErrStream os_(buf_, sizeof(buf_));                                            \
        sub_0e2e430(os_, text);                                                           \
        if (g_1c06a18->Message(3, 0, buf_, EASE_PENETRATION_FILE, line))                  \
            __builtin_debugtrap();                                                        \
    } while (0)

struct Unk_World;
I32 sub_0f75a20(Unk_World* pWorld, void* pAction);   // remove action [I]

// Single-entity action base (library). [V offsets]
class Unk_UnaryAction
{
public:
    Unk_UnaryAction(Unk_RigidBody* pEntity, U64 userData);   // sub_0f58940
    virtual ~Unk_UnaryAction();                              // sub_0f58a50
    virtual void  vf_10();
    virtual void* vf_18();
    virtual void  vf_20(const Unk_StepInfo& info);
    virtual void  vf_28();
    virtual void  vf_30();
    virtual void  vf_38();
    virtual void* vf_40();

    static void operator delete(void* p)
    {
        tls_m018->m_pHeap->BlockFree(p, ((Unk_UnaryAction*)p)->m_memSizeAndFlags);
    }

    U16            m_memSizeAndFlags;   // +0x08
    U8             pad_0a[0x26];
    Unk_RigidBody* m_pEntity;           // +0x30
};

static inline float& BodyValue(Unk_RigidBody* p) { return *(float*)((U8*)p + 0x88); }
static inline Unk_World* BodyWorld(Unk_RigidBody* p) { return *(Unk_World**)((U8*)p + 0x10); }

extern U8 g_1c111e0[];   // class descriptor returned by slot 3

// ---- the action ---------------------------------------------------------------------------

class Unk_EasePenetrationAction : public Unk_UnaryAction
{
public:
    Unk_EasePenetrationAction(Unk_RigidBody* pBody);
    virtual ~Unk_EasePenetrationAction();
    virtual void* vf_18();
    virtual void  vf_20(const Unk_StepInfo& info);
    virtual void  vf_30();
    virtual void* vf_40();

    float m_time;        // +0x38
    float m_saved;       // +0x3c saved body value
    float m_duration;    // +0x40 1.0
    float m_scale;       // +0x44 6.0
    U8    pad_48[4];
    U8    m_flag;        // +0x4c
    U8    pad_4d[3];
    float m_50;          // +0x50 0.5
};

// @func 0x008e9440
// Constructor: save the body value and scale it by 6.
Unk_EasePenetrationAction::Unk_EasePenetrationAction(Unk_RigidBody* pBody)
    : Unk_UnaryAction(pBody, 0)
{
    m_time = 0.0f;
    m_saved = BodyValue(pBody);
    m_duration = 1.0f;
    m_scale = 6.0f;
    m_flag = 0;
    m_50 = 0.5f;
    BodyValue(pBody) = m_saved * 6.0f;
}

// @func 0x008e94b0
// Slot 4 (step): blend the body value from saved*scale back to saved over m_duration, then
// remove the action from the body's world.
void Unk_EasePenetrationAction::vf_20(const Unk_StepInfo& info)
{
    Unk_RigidBody* pBody = m_pEntity;
    // Q14: Calculate the scaled start value before loading the interpolation times.
    float saved = m_saved;
    float start = saved * m_scale;
    float time = m_time;
    float duration = m_duration;
    float t = time / duration;
    float u = 1.0f - t;
    BodyValue(pBody) = saved * t + start * u;
    m_time = time + info.m_deltaTime;
    if (m_time >= duration)
        sub_0f75a20(BodyWorld(pBody), this);
}

// @func 0x008e9510
// Reports "Not allowed" (line 0x5e).  UNRESOLVED: which slot / parameters (no references).
void sub_08e9510()
{
    RECON_HK_ERROR("Not allowed", 0x5e);
}

// @func 0x008e95c0 sym=_ZN25Unk_EasePenetrationActionD0Ev
// @func 0x008e9590 sym=_ZN25Unk_EasePenetrationActionD2Ev
// Destructor: restore the saved body value.
Unk_EasePenetrationAction::~Unk_EasePenetrationAction()
{
    if (m_pEntity)
        BodyValue(m_pEntity) = m_saved;
}

// @func 0x008e9620
// Slot 8 (clone): not supported, reports "Not allowed" (line 0x6c) and returns NULL.
void* Unk_EasePenetrationAction::vf_40()
{
    RECON_HK_ERROR("Not allowed", 0x6c);
    return NULL;
}

// @func 0x008e96b0
// Slot 3: the class descriptor g_1c111e0.
void* Unk_EasePenetrationAction::vf_18()
{
    return g_1c111e0;
}

// @func 0x008e96c0
// Slot 6: empty.  UNRESOLVED: parameters.
void Unk_EasePenetrationAction::vf_30()
{
}
