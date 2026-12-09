// shared/src/gamelib/gameplay/ai/controller/animaction-controller.cpp (TU 881, 0x877540..0x877685,
// 10 functions).  Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The base class of the AI animation-action controllers.  Its vtable is vt_14e54a8 (8 slots);
// some 20 derived controller vtables (0x14921d8 ... 0x14e52c8) reuse slots 2..7.  It holds
// the owning nav character (+0x08) and its nav control (+0x10), named by the assert
// expressions 'm_pNavCharacter' / 'm_pNavControl'.
//
// Names with image evidence: GetCharacter, GetNavControl (assert function names).  The class
// name and the virtual slots stay placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"

typedef uint8_t  U8;
typedef int64_t  I64;

#define ANIMACTION_CONTROLLER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/controller/animaction-controller.cpp"

struct Unk_NavCharacter;
struct Unk_NavControl;

// vt_14e54a8. [V layout]
class Unk_AnimActionController
{
public:
    virtual ~Unk_AnimActionController();                                  // slot 0/1
    virtual void Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl);   // slot 2
    virtual void vf_18();                                                 // slot 3
    virtual void vf_20();                                                 // slot 4
    virtual void vf_28();                                                 // slot 5
    virtual void Relocate(I64 delta, uintptr_t lo, uintptr_t hi);          // slot 6 INFERRED name
    virtual void vf_38();                                                 // slot 7

    Unk_NavCharacter* GetCharacter() const;
    Unk_NavControl*   GetNavControl() const;

    Unk_NavCharacter* m_pNavCharacter;   // +0x08
    Unk_NavControl*   m_pNavControl;     // +0x10
};

// @func 0x00877540
// Slot 2: store the owner and its nav control.  INFERRED: role.
void Unk_AnimActionController::Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl)
{
    m_pNavCharacter = pNavChar;
    m_pNavControl = pNavControl;
}

// @func 0x00877550
// Slot 3: forget the owner and its nav control.  INFERRED: role (shutdown / reset).
void Unk_AnimActionController::vf_18()
{
    m_pNavCharacter = NULL;
    m_pNavControl = NULL;
}

// @func 0x00877560
// Slot 4: empty in the base.  UNRESOLVED: parameters.
void Unk_AnimActionController::vf_20()
{
}

// @func 0x00877570
// Slot 5: forwards to slot 4.  UNRESOLVED: parameters (any are passed through unchanged).
void Unk_AnimActionController::vf_28()
{
    vf_20();
}

static inline void Unk_Relocate(void*& p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)   // pointer compares (reproduces the branch order)
        p = q + delta;
}

// @func 0x00877580
// Slot 6: relocate the two pointers when they lie in [lo, hi).
void Unk_AnimActionController::Relocate(I64 delta, uintptr_t lo, uintptr_t hi)
{
    Unk_Relocate((void*&)m_pNavCharacter, delta, lo, hi);
    Unk_Relocate((void*&)m_pNavControl, delta, lo, hi);
}

// @func 0x008775c0
// Slot 7: empty in the base.  UNRESOLVED: parameters.
void Unk_AnimActionController::vf_38()
{
}

// @func 0x008775d0
// Name: DB 'GetCharacter' [string-evidence: assert function name, expression 'm_pNavCharacter'].
Unk_NavCharacter* Unk_AnimActionController::GetCharacter() const
{
    RECON_ASSERT(m_pNavCharacter, "m_pNavCharacter", ANIMACTION_CONTROLLER_FILE, "GetCharacter", 0x2b);
    return m_pNavCharacter;
}

// @func 0x00877620
// Name: DB 'GetNavControl' [string-evidence: assert function name, expression 'm_pNavControl'].
Unk_NavControl* Unk_AnimActionController::GetNavControl() const
{
    RECON_ASSERT(m_pNavControl, "m_pNavControl", ANIMACTION_CONTROLLER_FILE, "GetNavControl", 0x31);
    return m_pNavControl;
}

// @func 0x00877680 sym=_ZN24Unk_AnimActionControllerD0Ev
// @func 0x00877670 sym=_ZN24Unk_AnimActionControllerD2Ev
// Destructor: nothing of its own (D1 0x877670; D0 0x877680 frees the object).
Unk_AnimActionController::~Unk_AnimActionController()
{
}
