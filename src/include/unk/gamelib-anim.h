// Provisional declarations for gamelib anim (shared/src/gamelib/anim/, TU 719 double-ap-blend.cpp).
// NOT an original header.  Owner: o55-gik-1.  Other agents may append; keep edits small.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from image
// text, [I] inferred.
#ifndef UNK_GAMELIB_ANIM_H
#define UNK_GAMELIB_ANIM_H

#include <stddef.h>
#include <stdint.h>

#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/process.h"       // U8, U32, U64

class NdGameObject;

// g_1156a40 (0x00ffffff, anim instance id reset value) is declared in unk/anim-layer.h; every
// constructor copies it into Unk_DoubleApBlend +0x18. [V 0x6fa5a1]
#include "unk/anim-layer.h"

// Double action-pack blend parameters (double-ap-blend.cpp).  Three constructors (0x6fa590,
// 0x6fa6c0, 0x6fa7e0) write every field below; size at least 0x126.  Class name is a placeholder
// (the file is double-ap-blend.cpp).
struct Unk_DoubleApBlend
{
    U32        m_00;        // +0x00 [V] animation id (key for sub_09b4c20, 0x6fb779)
    U32        m_04;        // +0x04 [V] 0
    float      m_08;        // +0x08 [V] constructor float args 0..3
    float      m_0c;        // +0x0c
    float      m_10;        // +0x10
    float      m_14;        // +0x14
    U32        m_18;        // +0x18 [V] g_1156a40
    U32        pad_1c;
    BoundFrame m_apRef0;    // +0x20 [V] first frame (0x6fa5fa)
    BoundFrame m_apRef1;    // +0x80 [V] second frame
    U64        m_e0;        // +0xe0 [V] 0
    bool       m_e8;        // +0xe8 [V] 1 when the first frame was given (0x6fa590, 0x6fa7e0)
    U8         pad_e9[3];
    U32        m_ec;        // +0xec [V] 0x6fa6c0 argument, else 0
    bool       m_f0;        // +0xf0 [V] 0
    bool       m_f1;        // +0xf1 [V] 0
    bool       m_f2;        // +0xf2 [V] 0
    bool       m_f3;        // +0xf3 [V] 0
    bool       m_f4;        // +0xf4 [V] constructor bool arg
    bool       m_f5;        // +0xf5 [V] constructor bool arg
    U8         pad_f6[2];
    U32        m_f8;        // +0xf8 [V] 0x6fa7e0 argument, else 0
    U32        pad_fc;
    Locator    m_100;       // +0x100 [V] 0x6fa7e0 only
    float      m_120;       // +0x120 [V] 0x6fa7e0 float arg 4, else 0
    bool       m_124;       // +0x124 [V] 0
    bool       m_125;       // +0x125 [V] 0

    Unk_DoubleApBlend(U32 animId, const BoundFrame& apRef0, const BoundFrame& apRef1, float f0, float f1,
                      float f2, float f3, bool b4, bool b5);                                    // 0x6fa590
    Unk_DoubleApBlend(U32 animId, U32 ec, const BoundFrame& apRef1, float f0, float f1, float f2,
                      float f3, bool b4, bool b5);                                              // 0x6fa6c0
    Unk_DoubleApBlend(U32 animId, U32 f8, const Locator& loc, const BoundFrame& apRef1, float f0,
                      float f1, float f2, float f3, float f120, bool b4, bool b5);              // 0x6fa7e0
    U32 sub_06fb760(NdGameObject* pObj) const;                                                  // 0x6fb760
};

// anim-control.cpp (TU 1114, not reconstructed): +0x38 of the anim control.  Same prototype as
// ss-animate.cpp's file-local declaration.
void* sub_09fa7c0(void* pAnimControl);

// anim-control.cpp (TU 1114): *(+0x40) or NULL; a float at +0xa0 of the result is set to 1 by
// ai/component/patrol.cpp (o55-gaic-1). [V 0x9f9630]
void* sub_09f9630(void* pAnimControl);

#endif // UNK_GAMELIB_ANIM_H
