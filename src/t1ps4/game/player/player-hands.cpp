// t1ps4/src/game/player/player-hands.cpp (TU 491, 0x4c7b70..0x4c8007, 8 functions; 5 reconstructed).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Player hands controller (0x140 bytes, vtable 0x14bae10), derived from a controller
// base (constructor 0x7f4ad0, vtable 0x14e3a80, member at +0x10 destroyed by 0xc7ea10).
// It drives the animation layer 0x2eaa36bc of the owner (+0x118).
//
// Not reconstructed (UNRESOLVED, notes in the DB): slots 6, 7 and 9 (0x4c7c30, 0x4c7d70,
// 0x4c7ea0 'Enable'), which fill a 0x70-byte animation request and call 0x9cd0d0.
//
// Names with image evidence: Enable (assert in 0x4c7ea0).  Class names are placeholders.
#include <stddef.h>
#include <stdint.h>

void* operator new(size_t size);
void  operator delete(void* p);
const uint8_t* sub_0a74fc0();   // clock; +0x10 frame counter

// Member of the base at +0x10 (destructor 0xc7ea10).
struct Unk_HandsBaseMember
{
    ~Unk_HandsBaseMember();
    uint8_t data[8];
};

// Controller base (other TU).
class Unk_HandsBase
{
public:
    Unk_HandsBase();                    // 0x7f4ad0
    virtual ~Unk_HandsBase() {}
    virtual void vf_10();               // 0x7f4b10
    virtual void vf_18();               // 0x7f4f90

    uint8_t             pad_08[8];
    Unk_HandsBaseMember m_10;           // +0x10
    uint8_t             pad_18[0x110];
};

class Unk_PlayerHands : public Unk_HandsBase
{
public:
    Unk_PlayerHands()
    {
        m_enabled = false;
        m_frame = 0;
        m_value = 0x14848c6b;
        m_134 = -1;
    }
    virtual ~Unk_PlayerHands();
    virtual void vf_18();
    virtual void vf_20();               // 0x7f4b30
    virtual void vf_28();               // 0x439ac0
    virtual void vf_30();               // 0x4c7c30
    virtual void vf_38();               // 0x4c7d70
    virtual void SetValue(int32_t value);
    virtual void Enable();              // 0x4c7ea0

    bool    m_enabled;                  // +0x128
    uint8_t pad_129[3];
    int32_t m_frame;                    // +0x12c
    int32_t m_value;                    // +0x130
    int32_t m_134;                      // +0x134
    uint8_t pad_138[8];
};

// @func 0x004c7b70
// Caller sub_049d6b0.
Unk_PlayerHands* sub_04c7b70()
{
    return new Unk_PlayerHands;
}

// @func 0x004c7bd0 sym=_ZN15Unk_PlayerHandsD2Ev
Unk_PlayerHands::~Unk_PlayerHands()
{
}

// @func 0x004c7bf0 sym=_ZN15Unk_PlayerHandsD0Ev

// @func 0x004c7c20
// Slot 3: the base implementation.
void Unk_PlayerHands::vf_18()
{
    Unk_HandsBase::vf_18();
}

// @func 0x004c7e70
// Slot 8: stores a value with the current frame.
void Unk_PlayerHands::SetValue(int32_t value)
{
    m_frame = *(const int32_t*)(sub_0a74fc0() + 0x10);
    m_value = value;
}
