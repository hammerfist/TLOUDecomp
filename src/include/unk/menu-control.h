// Control hierarchy and settings in t1ps4/src/game/menu/ (TUs 388, 379 and menu factories).
// NOT an original header. Owner: menu2. [V] observed offsets and slots, [I] inferred types.
#pragma once

#include "unk/game-menu.h"
#include "../../shared/corelib/memory/allocator-pool.h"   // Unk_AllocatorPool_14f47b0 (g_16786d0 +0x3b0)

// [V] Fields assigned by InitControlSettings, 0x337690. Offsets named in hex.
struct Unk_151b7f8
{
    float m_00, m_04;
    Unk_Vec4f m_08, m_18, m_28, m_38, m_48;
    Unk_031cd10Params m_58;
    uint32_t pad_84;
    float m_88, m_8c, m_90;
    Unk_Vec4f m_94, m_a4;
    float m_b4, m_b8, m_bc, m_c0;
    Unk_Vec4f m_c4;
    uint32_t m_d4[3];
    float m_e0, m_e4;
    uint8_t m_e8, pad_e9[3];
    Unk_Vec4f m_ec;
    float m_fc, m_100, m_104, m_108, m_10c, m_110;
    int32_t m_114;
    float m_118, m_11c;
};
static_assert(offsetof(Unk_151b7f8, m_a4) == 0xa4, "control colour");
static_assert(sizeof(Unk_151b7f8) == 0x120, "button settings follow");
extern Unk_151b7f8 g_151b7f8;
extern uint8_t g_1590d58, g_1590d59, g_1590d5a, g_1590d5c;
extern uint32_t g_151c020;  // [V] 0x338a60
extern void* g_1590218;    // [V] 0x35e800

// [I] Separate settings records, grouped by the stores in their initializers.
// Only bytes explicitly written are members. Gaps in the draw blocks are preserved.
struct Unk_151b918
{
    float m_00;
    Unk_Vec4f m_04;
    float m_14, m_18;
    uint32_t pad_1c;
    Unk_031cd10Params m_20;
    uint32_t pad_4c;
    float m_50[11];
};
extern Unk_151b918 g_151b918;

struct Unk_151bf88
{
    Unk_Vec4f m_00, m_10;
    Unk_031cd10Params m_20;
    uint32_t pad_4c;
    float m_50, m_54;
    Unk_Vec4f m_58;
    Unk_031cd10Params m_68;
};
extern Unk_151bf88 g_151bf88;
void InitControlSettings();
void InitControlButtonSettings();
void InitControlDropdownSettings();

// Same stores and constants in 0x337b10 and 0x34ce00 [V]. The two guards
// are independent, and 0x3380e0 deliberately skips g_1590d5b.
extern uint8_t g_1590d5b;
struct Unk_151b998
{
    float m_00;
    uint32_t pad_04;
    Unk_031cd10Params m_08;
    uint32_t pad_34;
    float m_38[8];
    Unk_031cd10Params m_58;
    uint32_t pad_84;
    float m_88, m_8c, m_90;
    float m_94[8];
    uint32_t pad_b4;
    Unk_031cd10Params m_b8;
    uint32_t pad_e4;
    float m_e8, m_ec, m_f0;
    uint32_t pad_f4;
    Unk_031cd10Params m_f8;
    uint32_t pad_124;
    float m_128, m_12c;
    Unk_031cd10Params m_130;
    uint32_t pad_15c;
    float m_160[6];
    Unk_031cd10Params m_178;
    uint32_t pad_1a4;
    Unk_031cd10Params m_1a8;
    uint32_t pad_1d4;
    Unk_031cd10Params m_1d8;
    uint32_t pad_204;
    float m_208[5];
    uint32_t pad_21c;
    Unk_031cd10Params m_220;
    uint32_t pad_24c;
    float m_250[22];
    int32_t m_2a8;
    uint32_t pad_2ac;
    Unk_031cd10Params m_2b0;
    uint32_t pad_2dc;
    float m_2e0[5];
};
static_assert(offsetof(Unk_151b998, m_2e0) == 0x2e0, "list settings");
extern Unk_151b998 g_151b998, g_151bc90;
void InitControlListSettings();
void InitControlExecutionListSettings();

// [V] Shared block from 0x338fb0. Reset by 0x301350 in both known callers.
// INFERRED: array boundaries from the two initialization loops and reset.
struct Unk_1590d60
{
    struct Entry
    {
        uint8_t pad_00[0x84];
        Unk_Vec4f m_84;
        uint8_t pad_94[0x10];
        Unk_MenuColorXform m_a4;
        uint8_t pad_cc[0x24];
        Unk_MenuColorXform m_f0;

        Entry() : m_84{} {}
    };
    struct Params
    {
        Unk_031cd10Params m_00;
        uint32_t pad_2c;
    };
    Unk_Vec4f m_00;
    Entry m_10[64];
    uint8_t pad_4610[0x448];
    Params m_4a58[64];
    uint8_t pad_5658[0x18];

    Unk_1590d60();
};
static_assert(sizeof(Unk_1590d60::Entry) == 0x118, "entry stride");
static_assert(offsetof(Unk_1590d60, m_4a58) == 0x4a58, "second array");
Unk_1590d60* sub_0338fb0();

// [V] The first 19 slots of each vtable have Control's layout. [I] Show
// only the known base and each table's overrides. UNRESOLVED: intermediate
// bases, extra virtuals beyond +0x90 and the complete derived object sizes.
// Do not use these partial declarations to allocate derived objects.

// [V] Update context fields observed by 0x339520, 0x353f50 and 0x358950.
struct Unk_0339520
{
    void* m_00;
    uint32_t m_08;
    float m_0c;
    uint8_t m_10;
};

class Unk_14ad788 : public Control
{
public:
    Unk_14ad788(void* host, uint32_t id, Unk_MenuDataSource* source, int flags, bool option);
    ~Unk_14ad788() override;
    void vf_30(void*) override;  // 0x33b780
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x33bbd0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x33c9d0
    void vf_50(bool active) override;  // 0x33c8f0
    bool vf_58() override;  // 0x33c920
    int vf_60() override;  // 0x36fe30
    uint8_t pad_ac[4];
    void* m_b0; // [V 0x33b660]
    Unk_MenuColorAnim* m_b8;
    uint32_t m_c0;  // [V] 0x33c8f0
    bool m_c4, m_c5;
};

class Unk_14ad830 : public Control
{
public:
    Unk_14ad830(uint32_t id, Unk_MenuDataSource* source, int flags, bool mode);
    ~Unk_14ad830() override;
    void vf_30(void*) override;  // 0x33cf80
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x33d7a0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x33e350
    void vf_50(bool active) override;  // 0x33e220
    bool vf_58() override;  // 0x33e530
    int vf_60() override;  // 0x36f150
    uint8_t m_ac;  // [V] 0x36f150
    bool m_ad; // [V 0x33cc70]
    uint8_t pad_ae[2];
    Unk_MenuColorAnim m_b0, m_10c;
    int32_t m_168, m_16c;
    bool m_170;
    virtual bool vf_98();
    virtual bool vf_a0();
    virtual void vf_a8(int value, int next);
    virtual bool vf_b0();
    virtual void vf_b8();

};

class Unk_14ad900 : public Unk_14ad830
{
public:
    Unk_14ad900(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ad900() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x33e800
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x33ed90
    bool vf_58() override;  // 0x33edf0
    void vf_a8(int value, int next) override;
};

class Unk_14ad9d0 : public Unk_14ad900
{
public:
    Unk_14ad9d0(void* host, Unk_MenuDataSource* source, int flags); // [V] 0x33eef0
    ~Unk_14ad9d0() override;
    void vf_30(void*) override;  // 0x33f130
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x33faa0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x340750
    void vf_50(bool active) override;  // 0x33f870
    int vf_60() override;  // 0x3407a0
    uint8_t pad_171[7];
    void* m_178;
    uint32_t m_180; // [V 0x33faa0] cached text hash
    float m_184, m_188, m_18c, m_190, m_194, m_198; // [V] 0x33eef0, 0x33f130
    void vf_a8(int value, int next) override;
};

class Unk_14adaa0 : public Unk_14ad830
{
public:
    Unk_14adaa0(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14adaa0() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x340860
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x340bd0
    bool vf_58() override;  // 0x340c30
};

class Unk_14adb70 : public Unk_14ad830
{
public:
    Unk_14adb70(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14adb70() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x340f50
    void vf_80() override;  // 0x370050
    void vf_a8(int value, int next) override;
    bool vf_b0() override;
};

class Unk_14adc40 : public Control
{
public:
    Unk_14adc40(void* unused, uint32_t id, Unk_MenuDataSource* source, int flags, bool a, bool b, bool c);
    ~Unk_14adc40() override;
    void vf_30(void*) override;  // 0x341560
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x344380
    void vf_50(bool active) override;  // 0x341910
    bool vf_58() override;  // 0x3419a0
    int vf_60() override;  // 0x344320
    bool vf_70() override;  // 0x370140
    void vf_80() override;  // 0x3418b0
    int8_t m_ac;  // [V 0x344320]
    uint8_t pad_ad[0x43];
    bool m_f0, m_f1, m_f2; // [V 0x341500]
};

class Unk_14adce8 : public Unk_14ad830
{
public:
    Unk_14adce8(void* host, uint32_t id, Unk_MenuDataSource* source, int limit, int flags, int margin, bool option);
    ~Unk_14adce8() override;
    void vf_30(void*) override;  // 0x3459a0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x3461a0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x34b310
    void vf_50(bool active) override;  // 0x34b4d0
    bool vf_58() override;  // 0x34b190
    int vf_60() override;  // 0x34b8b0
    bool vf_70() override;  // 0x3701d0
    void vf_80() override;  // 0x346070
    void vf_a8(int value, int next) override;
    bool vf_b0() override;
    // [V] 0x345340 / 0x34d270
    uint8_t pad_171[7];
    void* m_178;
    uint32_t pad_180;
    int32_t m_184, m_188, m_18c;
    int32_t m_190; // [V 0x34d480] scroll direction
    float m_194;
    Unk_MenuColorXform m_198;
    int32_t m_1c0;
    float m_1c4, m_1c8, m_1cc; // [V 0x34d8b0]
    bool m_1d0;
    uint8_t pad_1d1[3];
    float m_1d4, m_1d8;
};

class Unk_14ade60 : public Unk_14ad830
{
public:
    Unk_14ade60(void* host, uint32_t id, Unk_MenuDataSource* source, int limit, int flags, int margin, bool option);
    ~Unk_14ade60() override;
    void vf_30(void*) override;  // 0x34d8b0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x34e1f0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x352a90
    void vf_50(bool active) override;  // 0x352c50
    bool vf_58() override;  // 0x352910
    int vf_60() override;  // 0x353030
    bool vf_70() override;  // 0x3702e0
    void vf_80() override;  // 0x34e0c0
    void vf_a8(int value, int next) override;
    bool vf_b0() override;
    // [V] 0x345340 / 0x34d270
    uint8_t pad_171[7];
    void* m_178;
    uint32_t pad_180;
    int32_t m_184, m_188, m_18c;
    int32_t m_190; // [V 0x34d480] scroll direction
    float m_194;
    Unk_MenuColorXform m_198;
    int32_t m_1c0;
    float m_1c4, m_1c8, m_1cc; // [V 0x34d8b0]
    bool m_1d0;
    uint8_t pad_1d1[3];
    float m_1d4, m_1d8;
};

class Unk_14adf30 : public Unk_14ad830
{
public:
    Unk_14adf30(void* host, uint32_t id, Unk_MenuDataSource* source);
    ~Unk_14adf30() override;
    void vf_30(void*) override;  // 0x3533e0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x353760
    void vf_50(bool active) override;  // 0x353300
    int vf_60() override;  // 0x3703d0
    uint8_t pad_171[7];
    void* m_178; // [V 0x353210]
    Unk_Vec4f m_180;
    float m_190;  // [V] 0x353300
    int32_t m_194;
    bool vf_98() override;
    bool vf_a0() override;
    void vf_a8(int value, int next) override;
    bool vf_b0() override;
};

class Unk_14ae000 : public Unk_14ad830
{
public:
    Unk_14ae000(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ae000() override;
    void vf_30(void*) override;  // 0x358d20
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x358e90
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35a700
    void vf_50(bool active) override;  // 0x358c40
    bool vf_58() override;  // 0x35a7c0
    void vf_a8(int value, int next) override;
    float m_174, m_178; // [V 0x358d20]
};

class Unk_14ae0d0 : public Unk_14ad830
{
public:
    Unk_14ae0d0(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ae0d0() override;
    void vf_30(void*) override;  // 0x35ab00
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35abb0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35b8d0
    void vf_50(bool active) override;  // 0x35aa20
    bool vf_58() override;  // 0x35b990
    void vf_a8(int value, int next) override;
    float m_174, m_178; // [V 0x35ab00]
};

class Unk_14ae1a0 : public Control
{
public:
    Unk_14ae1a0(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ae1a0() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35b9d0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35c410
    bool vf_58() override;  // 0x370570
};

class Unk_14ae248 : public Control
{
public:
    Unk_14ae248(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ae248() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35c4c0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35c960
    bool vf_58() override;  // 0x370600
};

class Unk_14ae2f0 : public Control
{
public:
    Unk_14ae2f0(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ae2f0() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35ca20
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35cd40
    bool vf_58() override;  // 0x370690
};

class Unk_14ae398 : public Control
{
public:
    Unk_14ae398(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ae398() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35ce00
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35d030
    bool vf_58() override;  // 0x370720
};

class Unk_14ae440 : public Control
{
public:
    Unk_14ae440(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ae440() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35d120
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35d2f0
    bool vf_58() override;  // 0x3707b0
};

class Unk_14ae4e8 : public Control
{
public:
    Unk_14ae4e8(void* host, uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ae4e8() override;
    void vf_30(void*) override;  // 0x35d3a0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35d4a0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35e800
    void vf_50(bool active) override;  // 0x35e7f0
    bool vf_58() override;  // 0x370840
    int vf_60() override;  // 0x370850
    void vf_80() override;  // 0x35e850
    uint8_t pad_ac[4];
    void* m_b0; // [V 0x35d330]
    uint32_t m_b8;  // [V] 0x35e850
    float m_bc;     // [V] 0x35d3a0
};

class Unk_14ae590 : public Unk_14ad830
{
public:
    Unk_14ae590(uint32_t id, Unk_MenuDataSource* source, int flags);
    ~Unk_14ae590() override;
    void vf_30(void*) override;  // 0x35ef00
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35f150
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35f7b0
    bool vf_58() override;  // 0x3708f0
    int vf_60() override;  // 0x35f030
    bool vf_70() override;  // 0x35eea0
    uint8_t pad_171[3];
    int32_t m_174; // [V 0x35ee80]
    float m_178; // [V 0x35ef00]
    void vf_a8(int value, int next) override;
};

class Unk_14ae660 : public Control
{
public:
    Unk_14ae660(uint32_t id, Unk_MenuDataSource* source, int flags); // 0x36e500
    ~Unk_14ae660() override;
    void vf_30(void*) override;  // 0x36e7d0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x36ebb0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x36ef90
    bool vf_58() override;  // 0x370980
    // [V 0x36e500, 0x36e7d0, 0x36ebb0] one centre mark and three mirrored pairs.
    float m_ac, m_b0, m_b4;
    uint32_t m_b8[4];
    float m_c8[4], m_d8[4];   // target angle and brightness
    float m_e8[4], m_f8[4];   // current angle and brightness
    float m_108[4], m_118[4]; // velocities
    uint32_t m_128;           // visibility mask
};

class Unk_14ae708 : public Control
{
public:
    ~Unk_14ae708() override;
    void vf_30(void*) override;  // 0x339520
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x3395e0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x33aff0
    bool vf_58() override;  // 0x36f020
    float m_ac;  // [V 0x339520]
};

class Unk_14ae7b0 : public Control
{
public:
    ~Unk_14ae7b0() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x33b520
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x33b610
    bool vf_58() override;  // 0x36f0c0
};

class Unk_14ae858 : public Unk_14ad830
{
public:
    ~Unk_14ae858() override;
    void vf_30(void*) override;  // 0x353f50
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x354100
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x355bb0
    bool vf_58() override;  // 0x354010
    int vf_60() override;  // 0x354080
};

class Unk_14ae928 : public Control
{
public:
    ~Unk_14ae928() override;
    void vf_30(void*) override;  // 0x357cd0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x356250
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x355f10
    bool vf_58() override;  // 0x36f280
    int vf_60() override;  // 0x358040
    bool vf_70() override;  // 0x358180
    uint32_t m_ac; // first visible row [V 0x357cd0]
    float m_b0;    // scroll offset
};

class Unk_14ae9d0 : public Control
{
public:
    ~Unk_14ae9d0() override;
    void vf_30(void*) override;  // 0x358950
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x3581e0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x358770
    bool vf_58() override;  // 0x3589f0
};

class Unk_14aea78 : public Control
{
public:
    ~Unk_14aea78() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x36d9d0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x36d910
};

class Unk_14aeb20 : public Control
{
public:
    ~Unk_14aeb20() override;
    void vf_30(void*) override;  // 0x35ecb0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35e880
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x35ec90
    bool vf_58() override;  // 0x36f410
    void vf_80() override;  // 0x35ed60
    void vf_88() override;  // 0x35edc0
    uint8_t pad_ac[4];
    bool m_b0; // fullscreen [V 0x35e880]
};

class Unk_14aebc8 : public Control
{
public:
    ~Unk_14aebc8() override;
    void vf_30(void*) override;  // 0x3606c0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x35f7d0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x3606a0
    bool vf_58() override;  // 0x36f4a0
    void vf_80() override;  // 0x360830
    void vf_88() override;  // 0x360930
    uint32_t m_ac, m_b0, m_b4, m_b8, m_bc; // [V 0x360830]
    float m_c0, m_c4;
    uint32_t m_c8, m_cc;
    float m_d0;
    uint8_t m_d4, m_d5, pad_d6[2];
    struct Unk_ProcessHandleRec* m_d8;
    uint32_t m_e0; // [V 0x360930]
};

class Unk_14aec70 : public Control
{
public:
    ~Unk_14aec70() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x360950
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x360c70
    bool vf_58() override;  // 0x36f530
};

class Unk_14aed18 : public Control
{
public:
    ~Unk_14aed18() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x360d90
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x361180
    bool vf_58() override;  // 0x36f5c0
};

class Unk_14aedc0 : public Control
{
public:
    ~Unk_14aedc0() override;
    void vf_30(void*) override;  // 0x361390
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x3611a0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x361350
    bool vf_58() override;  // 0x36f650
};

class Unk_14aee68 : public Control
{
public:
    ~Unk_14aee68() override;
    void vf_30(void*) override;  // 0x3617a0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x361510
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x361760
    bool vf_58() override;  // 0x36f6e0
};

class Unk_14aef10 : public Control
{
public:
    ~Unk_14aef10() override;
    void vf_30(void*) override;  // 0x3635b0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x3617b0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x363590
    bool vf_58() override;  // 0x36f770
};

class Unk_14aefb8 : public Control
{
public:
    ~Unk_14aefb8() override;
    void vf_30(void*) override;  // 0x3656d0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x3635c0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x3656b0
    bool vf_58() override;  // 0x36f800
};

class Unk_14af060 : public Control
{
public:
    ~Unk_14af060() override;
    void vf_30(void*) override;  // 0x366750
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x3656e0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x366700
    bool vf_58() override;  // 0x36f890
};

class Unk_14af108 : public Control
{
public:
    ~Unk_14af108() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x3667c0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x367860
    bool vf_58() override;  // 0x36f920
};

class Unk_14af1b0 : public Control
{
public:
    ~Unk_14af1b0() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x3678b0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x367f90
    bool vf_58() override;  // 0x36f9b0
};

class Unk_14af258 : public Control
{
public:
    ~Unk_14af258() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x367fe0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x369410
    bool vf_58() override;  // 0x36fa40
};

class Unk_14af300 : public Control
{
public:
    ~Unk_14af300() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x369460
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x36add0
    bool vf_58() override;  // 0x36fad0
};

class Unk_14af3a8 : public Control
{
public:
    ~Unk_14af3a8() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x36ae70
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x36b940
    bool vf_58() override;  // 0x36fb60
};

class Unk_14af450 : public Control
{
public:
    ~Unk_14af450() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x36b990
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x36c0b0
    bool vf_58() override;  // 0x36fbf0
};

class Unk_14af4f8 : public Control
{
public:
    ~Unk_14af4f8() override;
    void vf_30(void*) override;  // 0x36d880
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x36cdc0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x36d830
    bool vf_58() override;  // 0x36fc80
};

class Unk_14af5a0 : public Control
{
public:
    ~Unk_14af5a0() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x36c100
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x36c8a0
    bool vf_58() override;  // 0x36fd10
};

class Unk_14af648 : public Control
{
public:
    ~Unk_14af648() override;
    void vf_30(void*) override;  // 0x36dde0
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;  // 0x36dea0
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx* ctx) override;  // 0x36e4c0
    bool vf_58() override;  // 0x36fda0
    float m_ac; // [V 0x36dde0]
};

// [V] 0x34ba90 constructs this control and the data-source wrapper.
// Slot +0x68 forwarding signature remains unresolved.
class Unk_14af6f0 : public Unk_MenuDataSource
{
public:
    int vf_000() override;
    void vf_008(int value) override;
    void vf_010() override;
    void vf_018() override;
    void vf_028() override;
    void vf_038() override;
    const char* vf_040() override;
    int vf_048() override;
    int vf_050() override;
    const char* vf_058(int, int) override;
    uint32_t vf_060(int, int) override;
    void vf_068() override;
    Unk_031cd10Params vf_070(int, uint32_t) override;
    uint32_t vf_078(int, uint32_t) override;
    bool vf_150() override;

    Unk_MenuDataSource* m_10;
    int32_t m_18;
};

class Unk_14addb8 : public Control
{
public:
    Unk_14addb8(void* host, uint32_t id, Unk_MenuDataSource* source, int flags, int margin, int limit);
    ~Unk_14addb8() override;
    void vf_30(void*) override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx*) override;
    void vf_50(bool active) override;
    int vf_60() override;
    int vf_68() override;

    uint8_t pad_ac[4];
    Unk_14adce8* m_b0;
    Unk_14af6f0* m_b8;
    uint8_t m_c0, pad_c1[3];
    float m_c4; // [V 0x34bcb0] open fraction
};

// [V] Used by menu layout (TU 374).
const char* sub_03382b0(const Control* c);
Unk_MenuColorXform sub_03389b0(const Control* c, bool useSettings);

// [V] Scrolling control, TU 387. 24 slots at 0x14ad620.
// Layout builders use the shared arena at 0x1590d60.
struct Unk_Layout376;
Unk_MenuColorXform sub_03384d0(Control* c, bool mode, bool check);
float sub_0338710(const Control* c);
Unk_MenuColorXform sub_0338950(float scale);

class Unk_14ad610 : public Unk_14ad830
{
public:
    Unk_14ad610(void* host, uint32_t id, Unk_MenuDataSource* source, int flags, bool mode);
    ~Unk_14ad610() override;
    void vf_30(void*) override;
    void vf_80() override;
    void Draw(Unk_WindowContext*, const Unk_MenuDrawCtx*) override;
    bool vf_58() override;
    Unk_MenuSize vf_48(const Unk_MenuDrawCtx*) override;
    void vf_50(bool active) override;
    int vf_60() override;
    void vf_a8(int, int) override;
    bool vf_b0() override;

    void* m_178;
    int m_180;
    bool m_184;
    int m_188;
    float m_18c;
};

void sub_0338380(Control* c, Unk_MenuControlSettings* settings);

// [V 0x35ecb0, 0x35ed60] fields referenced by the control's preview callbacks.
// TU 861 callback parameters inferred at these sites.
// Defined in TU 861 (0x84b980..0x84bba1, src/unsorted/tu_0861.cpp): constructor 0x84b980,
// destructor 0x84ba90, static initialiser 0x84bb70.  Every function of its API there returns 0.
struct Unk_16786d0
{
    Unk_16786d0();    // 0x84b980 (TU 861)
    ~Unk_16786d0();   // 0x84ba90 (TU 861)

    uint8_t pad_00[0x2d0];
    alignas(16) uint64_t m_thread2d0[2];   // +0x2d0 [V 0x84b98a] Thread ('.\corelib/system/platform/thread.h')
    alignas(16) uint8_t m_mutex2e0[0x20];  // +0x2e0 [V 0x84b9d3] Mutex ('.\corelib/system/platform/mutex.h')
    alignas(16) uint64_t m_thread300[2];   // +0x300 [V 0x84ba1c] Thread
    uint8_t pad_310[0x38];
    uint64_t m_348[2];                     // +0x348 [V 0x84ba67] zeroed by the constructor
    uint8_t m_358;                         // +0x358 [V 0x84ba6f] zeroed by the constructor
    uint8_t pad_359[0x37], m_390, pad_391[0x17];
    uint8_t* m_3a8;
    Unk_AllocatorPool_14f47b0 m_pool;      // +0x3b0 [V 0x84ba76, 0x84ba90] unnamed (NULL name)
    uint8_t pad_480[0x4c];
    int32_t m_4cc;
    uint32_t m_4d0;
};
extern Unk_16786d0 g_16786d0;
int sub_084bae0(Unk_16786d0*, void*, uint32_t, int);
int sub_084baf0(Unk_16786d0*, float);   // returns 0 (xor eax, eax at 0x84baf0); callers ignore it
int sub_084bb00(Unk_16786d0*);          // returns 0 (xor eax, eax at 0x84bb00); callers ignore it

// TU 861: return types inferred from gallery draw, 0x315557..0x315889.
int sub_084bb40(Unk_16786d0*);
int sub_084bb50(Unk_16786d0*);
void* sub_084bac0(Unk_16786d0*);
// TU 861 functions with no recorded caller: each is `xor eax, eax; ret`.  Arguments UNRESOLVED
// (none is read); a 32-bit return is INFERRED from the eax write.
int sub_084baa0();
int sub_084bab0();
int sub_084bad0();
int sub_084bb10();
int sub_084bb20();
int sub_084bb30();
int sub_084bb60();

void sub_0370a90(int8_t* data, int count, int (*compare)(const int8_t*, const int8_t*), int8_t* temp, int bytes);
