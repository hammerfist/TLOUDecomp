// Shared provisional declarations for the game menu code (t1ps4/src/game/menu/): the menu
// control base (menucontrol.cpp TU 388), the data source (menudatasource.cpp TU 383), the
// helper TUs 381 / 382 / 386 (no path) and the clip control (control-clip.cpp TU 379).
// NOT an original header.  Owner: o55-gmenu-2.  Others may append; do not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text
// (assert text, function-name strings), [I] inferred.
#ifndef UNK_GAME_MENU_H
#define UNK_GAME_MENU_H

#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/render.h"   // Unk_Vec4f, Unk_HudTexRef, Unk_WindowContext
#include "unk/simd-vec.h" // Unk_Vec4

// ---- small value types --------------------------------------------------------------------

// Rectangle x, y, w, h.  Returned through a hidden sret pointer and copied member by member
// (four dword moves, 0x304728), so the type has a user-provided copy constructor [V]; the
// assignment stays implicit (16-byte vmovups copies, 0x30615a).  Name UNRESOLVED.
struct Unk_MenuRect
{
    float x, y, w, h;
    Unk_MenuRect() {}
    Unk_MenuRect(float ax, float ay, float aw, float ah) : x(ax), y(ay), w(aw), h(ah) {}
    Unk_MenuRect(const Unk_MenuRect& o) : x(o.x), y(o.y), w(o.w), h(o.h) {}
};

// Two floats returned through sret (non-trivial, [V 0x3386ea, 0x32c5f4]).  Width / height [I].
struct Unk_MenuSize
{
    float x, y;
    Unk_MenuSize() {}
    Unk_MenuSize(float ax, float ay) : x(ax), y(ay) {}
    Unk_MenuSize(const Unk_MenuSize& o) : x(o.x), y(o.y) {}
};

// 0x28-byte colour transform built by sub_031a9b0 from the constant {1,1,1,1, 1,0,0,1, 0,0}
// (0x10cb020) [V].  sub_031ac90 multiplies lanes 0-4 and 7 and adds lanes 5, 6, 8, 9 [V].
// INFERRED role (multiply / add colour terms).  TU 381 (no path), not reconstructed.
struct Unk_MenuColorXform
{
    float m[10];
    Unk_MenuColorXform();                                         // 0x31a9b0
    Unk_MenuColorXform(const Unk_MenuColorXform& o);              // 0x31a9f0 copy [V]
};
Unk_MenuColorXform* sub_031aac0(Unk_MenuColorXform* pDst, const Unk_Vec4* pSrc);   // 0x31aac0 m[1..4] = src [V]
Unk_MenuColorXform* sub_031ac90(Unk_MenuColorXform* pDst, const Unk_MenuColorXform* pSrc);   // 0x31ac90 combine [V]

// Eight bytes copied as one qword; 4-byte aligned (it sits at +0xcc of the clip) [V 0x3053d2].
// Content UNRESOLVED.
struct Unk_MenuPair
{
    uint32_t m[2];
};

// ---- menu clip pages (looked up by id with LookupPointerOrDefault) -------------------------

// One clip, 0x100 bytes (array stride 0x100 [V 0x305b8d]).  Fields at the offsets the
// control-clip code touches; roles [I] from how they are copied into the draw item (0x305230).
// The "alt" fields are the values blended in while the clip is in its second state.
struct Unk_MenuClip
{
    Unk_Vec4f m_rect;        // +0x00 [V] x, y, w, h
    Unk_Vec4f m_uv;          // +0x10 [V] -> item +0x10
    Unk_Vec4f m_color;       // +0x20 [V] -> item colour xform +0x38
    Unk_Vec4f m_textColor;   // +0x30 [V] -> item colour xform +0x60
    uint32_t  m_texId;       // +0x40 [V] texture id; also a data-source key (0x304340)
    uint8_t   pad_44[0xc];
    Unk_MenuPair m_50;       // +0x50 [V] -> item +0xa8
    Unk_MenuPair m_58;       // +0x58 [V] -> item +0xb0
    uint32_t  m_textId;      // +0x60 [V] text id (sub_0be50f0); also a data-source key
    float     m_64;          // +0x64 [V] -> text colour xform lane 0
    float     m_68;          // +0x68 [V] -> item +0xbc
    float     m_6c;          // +0x6c [V] -> item +0xa0
    Unk_Vec4f m_70;          // +0x70 [V] -> item +0x90
    bool      m_80;          // +0x80 [V] -> item +0xc0
    uint8_t   m_81;          // +0x81 [V] selectable [I]
    uint8_t   pad_82[2];
    uint32_t  m_nameId;      // +0x84 [V] clip id (searched by sub_0305b10); also a data-source key
    uint32_t  m_linkId;      // +0x88 [V] id of a linked clip on the same page
    Unk_Vec4f m_altRect;     // +0x8c [V]
    Unk_Vec4f m_altUv;       // +0x9c [V]
    Unk_Vec4f m_altColor;    // +0xac [V]
    Unk_Vec4f m_altTextColor;// +0xbc [V]
    Unk_MenuPair m_cc;       // +0xcc [V] -> item +0xa8 (alt)
    Unk_MenuPair m_d4;       // +0xd4 [V] -> item +0xb0 (alt)
    uint32_t  m_altTexId;    // +0xdc [V]
    uint8_t   pad_e0[0xc];
    uint32_t  m_altTextId;   // +0xec [V]
    float     m_altF0;       // +0xf0 [V] alt of m_64
    float     m_altF4;       // +0xf4 [V] alt of m_68
    uint32_t  m_f8;          // +0xf8 [V] data-source key; non-zero selects sub_03061e0 in Draw
    uint8_t   pad_fc[4];
};

// Clip page: the record LookupPointerOrDefault(control id) returns [V 0x307e8e, 0x307fe0].
struct Unk_MenuClipPage
{
    Unk_MenuClip* m_clips;   // +0x00 [V]
    int32_t       m_count;   // +0x08 [V] (signed compares)
};

// Layout cache entry, 0x14 bytes [V: 0x80 entries in 0xa00 bytes, 0x306a03].
struct Unk_MenuClipLayout
{
    Unk_Vec4f m_rect;        // +0x00 [V]
    int16_t   m_clip;        // +0x10 [V] clip index
    int16_t   m_index;       // +0x12 [V] data index
    Unk_MenuClipLayout()
    {
        m_rect.m[0] = 0.0f; m_rect.m[1] = 0.0f; m_rect.m[2] = 0.0f; m_rect.m[3] = 0.0f;
        m_clip = -1;
        m_index = -1;
    }
};

// ---- draw item ----------------------------------------------------------------------------

// Draw parameters of one clip, built on the stack (0x305fad) and handed to the data source
// (vf_188) and to sub_0304880.  0xc8 bytes [I: last field +0xc0].
struct Unk_MenuDrawItem
{
    Unk_MenuRect       m_rect;      // +0x00 [V]
    Unk_Vec4f          m_uv;        // +0x10 [V] {0, 0, 1, 1}; m[2..3] scale the texture size
    Unk_HudTexRef      m_tex;       // +0x20 [V] {0, -1}
    uint64_t           m_30;        // +0x30 [V] 0
    Unk_MenuColorXform m_color;     // +0x38 [V]
    Unk_MenuColorXform m_textColor; // +0x60 [V]
    const char*        m_text;      // +0x88 [V]
    Unk_Vec4f          m_90;        // +0x90 [V]
    float              m_a0;        // +0xa0 [V]
    uint32_t           m_a4;        // +0xa4 [V]
    Unk_MenuPair       m_a8;        // +0xa8 [V]
    Unk_MenuPair       m_b0;        // +0xb0 [V]
    int32_t            m_index;     // +0xb8 [V] data index
    float              m_bc;        // +0xbc [V]
    bool               m_c0;        // +0xc0 [V] passed to sub_031ce40 (r8, movzx: a bool)
    bool               m_c1;        // +0xc1 [V] cleared by the constructor
    uint8_t            pad_c2[6];

    // Inline constructor [V 0x305fad..0x306047].  UNRESOLVED: +0x20 and +0x24 are cleared as
    // two dwords, so the texture reference may be three dwords rather than {pointer, index}.
    Unk_MenuDrawItem()
        : m_rect(0.0f, 0.0f, 0.0f, 0.0f)
    {
        m_uv.m[0] = 0.0f;
        m_uv.m[1] = 0.0f;
        m_uv.m[2] = 1.0f;
        m_uv.m[3] = 1.0f;
        m_tex.m_table = NULL;
        m_tex.m_index = 0xffffffff;
        m_30 = 0;
        m_text = NULL;
        m_90.m[0] = 0.0f; m_90.m[1] = 0.0f; m_90.m[2] = 0.0f; m_90.m[3] = 0.0f;
        m_a0 = 0.0f;
        m_a4 = 0;
        m_a8.m[0] = 0; m_a8.m[1] = 0;
        m_b0.m[0] = 0; m_b0.m[1] = 0;
        m_index = 0;
        m_bc = 0.0f;
        m_c0 = false;
        m_c1 = false;
    }
};

// Parent state handed down the clip draw (built in Draw 0x306810): the running rectangle, the
// colour transform the clip colours are combined with, and +0x38 passed to sub_0304880 [V].
struct Unk_MenuClipParent
{
    Unk_MenuRect       m_rect;      // +0x00 [V]
    Unk_MenuColorXform m_xform;     // +0x10 [V]
    Unk_WindowContext* m_pWin;      // +0x38 [V] Draw's window context (may be NULL)
};

// Second argument of the draw path: m_00 is handed to sub_031ce40 [V 0x304648, 0x3386b9] with
// the colour transform at +0x08 [V 0x3386bc]; Draw copies m_xform.m[4], m[8], m[9] [V 0x306ab1].
struct Unk_MenuDrawCtx
{
    void*              m_00;      // +0x00 [V]
    Unk_MenuColorXform m_xform;   // +0x08 [V]
};

// ---- data source (menudatasource.cpp, TU 383), slot offsets [V] ---------------------------
class Unk_MenuDataSource
{
public:
    virtual void vf_000();
    virtual void vf_008();
    virtual void vf_010();
    virtual void vf_018();   // [V 0x338253] called by ~Control
    virtual void vf_020();
    virtual void vf_028();
    virtual void vf_030();
    virtual void vf_038();
    virtual void vf_040();
    virtual void vf_048();
    virtual void vf_050();
    virtual void vf_058();
    virtual void vf_060();
    virtual void vf_068();
    virtual void vf_070();
    virtual void vf_078();
    virtual void vf_080();
    virtual void vf_088();
    virtual void vf_090();
    virtual void vf_098();
    virtual void vf_0a0();
    virtual void vf_0a8();
    virtual void vf_0b0();
    virtual void vf_0b8();
    virtual void vf_0c0();
    virtual void vf_0c8();
    virtual void vf_0d0();
    virtual void vf_0d8();
    virtual void vf_0e0();
    virtual void vf_0e8();
    virtual void vf_0f0();
    virtual void vf_0f8();
    virtual void vf_100();
    virtual void vf_108();
    virtual void vf_110();
    virtual void vf_118();
    virtual void vf_120();
    virtual void vf_128();
    virtual void vf_130();
    virtual void vf_138();
    virtual void vf_140();
    virtual void vf_148();
    virtual void vf_150();
    virtual void vf_158();
    virtual int  vf_160(uint32_t id, int index);                 // [V 0x30596e] state [I]
    virtual bool vf_168(uint32_t id, int index);                 // [V 0x305a9e]
    virtual void vf_170();
    virtual bool vf_178(uint32_t id, int index, bool on);        // [V 0x305ec3]
    virtual void vf_180();
    virtual void vf_188(uint32_t id, Unk_MenuDrawItem* pItem);   // [V 0x30576b]
    virtual void vf_190();
    virtual bool vf_198(uint32_t id, int index, int what);       // [V 0x307f2f]
};

// ---- menucontrol.cpp (TU 388), not reconstructed -------------------------------------------

// Object at Control +0x80 (returned by the non-inline getter sub_0338390) [V].
struct Unk_MenuControlSettings
{
    uint8_t  pad_00[0x60];
    uint16_t m_60;           // +0x60 [V 0x30823e] 0xffff / 0 tested
    int16_t  m_62;           // +0x62 [V 0x33869b]
};

// Control [N: __FUNCTION__ 'Control' of the constructor 0x338150, file menucontrol.cpp].
// vtable vt_14ad6e0, 19 slots [V].  Layout from the constructor 0x338150 and the clip control.
class Control
{
public:
    Control(uint32_t id, Unk_MenuDataSource* pDataSource, int a);   // 0x338150
    virtual void vf_00();                                       // 0x338740
    virtual void vf_08();                                       // 0x338800
    virtual void vf_10();                                       // 0x3387a0
    virtual bool vf_18();                                       // 0x2fcb50
    virtual ~Control();                                         // 0x338230 / 0x338270
    virtual void vf_30(void* p);                                // 0x3383a0
    virtual void Draw(Unk_WindowContext* pWin, const Unk_MenuDrawCtx* pCtx);   // 0x3383e0 [N 'Draw' in the clip override]
    virtual void vf_40();                                       // 0x2fcb60
    virtual Unk_MenuSize vf_48(const Unk_MenuDrawCtx* pCtx);   // 0x338630 [V sret]
    virtual void vf_50(bool b);                                 // 0x338a60
    virtual bool vf_58();                                       // 0x338320
    virtual int  vf_60();                                       // 0x36f030
    virtual int  vf_68();                                       // 0x3082b0 (inline, emitted in TU 379)
    virtual bool vf_70();                                       // 0x337640
    virtual void vf_78();                                       // 0x3390a0
    virtual void vf_80();                                       // 0x2fcbc0
    virtual void vf_88();                                       // 0x2fcbd0
    virtual void vf_90();                                       // 0x339100

    Unk_MenuControlSettings* sub_0338390() const;               // 0x338390 returns m_80

    // menucontrol.h inline accessors: two definitions (assert lines 0xdf and 0xe0) [N].
    Unk_MenuDataSource* GetDataSource();
    Unk_MenuDataSource* GetDataSource() const;

    bool                     m_08;       // +0x08 [V 0x307e44] active [I]
    uint8_t                  pad_09[7];
    uint32_t                 m_id;       // +0x10 [V] clip page id (LookupPointerOrDefault)
    uint8_t                  pad_14[4];
    Unk_MenuDataSource*      m_pDataSource;   // +0x18 [N assert 'm_pDataSource']
    Unk_MenuColorXform       m_20;       // +0x20 [V]
    Unk_MenuColorXform       m_48;       // +0x48 [V]
    float                    m_70;       // +0x70 [V] 1.0
    uint8_t                  pad_74[0xc];
    Unk_MenuControlSettings* m_80;       // +0x80 [V]
    uint8_t                  pad_88[0x18];
    uint64_t                 m_a0;       // +0xa0 [V]
    int32_t                  m_a8;       // +0xa8 [V]
};

#define MENU_CONTROL_H_FILE ".\\game/menu/menucontrol.h"

inline Unk_MenuDataSource* Control::GetDataSource()
{
    RECON_ASSERT(m_pDataSource, "m_pDataSource", MENU_CONTROL_H_FILE, "GetDataSource", 0xdf);
    return m_pDataSource;
}
inline Unk_MenuDataSource* Control::GetDataSource() const
{
    RECON_ASSERT(m_pDataSource, "m_pDataSource", MENU_CONTROL_H_FILE, "GetDataSource", 0xe0);
    return m_pDataSource;
}

// 0x337670: reorders a colour (shuffles 0x41, 0x78: (a, b, c, d) -> (b, c, d, a)) [V].
Unk_Vec4 sub_0337670(Unk_Vec4f c);

// ---- control-clip.cpp (TU 379): the clip control -------------------------------------------

// (clip, data index) pair; written as one 8-byte store [V 0x30443c, 0x308210].
struct Unk_ClipSel
{
    int32_t m_clip;
    int32_t m_index;
};

// Clip control (vtable vt_14a7f50, 19 slots; built by CreateControl 0x3197f0 through the
// constructor 0x304420).  No type-registration record: named by vtable.
class Unk_14a7f50 : public Control
{
public:
    Unk_14a7f50(uint32_t id, Unk_MenuDataSource* pDataSource, int a);   // 0x304420
    virtual bool vf_18();                                       // 0x308230
    virtual ~Unk_14a7f50();                                     // 0x308270 / 0x308280
    virtual void vf_30(void* p);                                // 0x307810 [N 'Update' assert]
    virtual void Draw(Unk_WindowContext* pWin, const Unk_MenuDrawCtx* pCtx);   // 0x306810
    virtual Unk_MenuSize vf_48(const Unk_MenuDrawCtx* pCtx);   // 0x3082a0
    virtual bool vf_58();                                       // 0x307fa0
    virtual int  vf_60();                                       // 0x308140
    virtual bool vf_70();                                       // 0x307e30
    virtual void vf_80();                                       // 0x308210
    virtual void vf_88();                                       // 0x308220

    bool sub_0306fe0(int dx, int dy, bool b, int* pClip, int* pIndex);   // 0x306fe0
    // UNRESOLVED: rsi is neither read by these two nor set by their caller (Draw); declared as an
    // unused pointer.
    void sub_0305b50(void* pUnused, const Unk_MenuDrawCtx* pCtx, int clip, int index,
                     Unk_MenuClipParent* pParent, const Unk_MenuClipPage* pPage);   // 0x305b50
    void sub_03061e0(void* pUnused, const Unk_MenuDrawCtx* pCtx, const Unk_MenuClipPage* pPage,
                     int* pClip, Unk_MenuClipParent* pParent);                      // 0x3061e0

    Unk_ClipSel m_prev;      // +0xac [V] {-1, -1} previous selection [I]
    Unk_ClipSel m_sel;       // +0xb4 [V] {-1, -1} selected clip, data index [I]
    int32_t  m_bc;           // +0xbc [V] frame of the last change [I] (0xc0000000)
    bool     m_c0;           // +0xc0 [V]
};

// Layout cache of the clip control being drawn (bss of TU 379; lea+load access [V]).
extern Unk_MenuClipLayout* g_158d348;   // [N? string 'g_menuClipLayoutCache' in Update, 0x307810]
extern Control*            g_158d350;
extern int32_t             g_158d358;   // entries used (<= 0x80)
extern Control*            g_158d360;   // control currently drawing [I]

// Flag of t1ps4/src/game/net (flow.cpp TU 409 and TU 420 also read it); while set, Draw skips
// the clip page 0x839c6fdb [V 0x30684f].  Owner TU UNRESOLVED.
extern bool g_15d1a02;

// ---- other menu helper TUs, not reconstructed ---------------------------------------------
Unk_MenuSize sub_032c5e0(const void* pTex);                    // TU 386: texture size [I] (sret [V])
Unk_MenuSize sub_031ce40(void* pFont, const Unk_MenuColorXform* pXform, const char* text,
                         float wrap, bool a, bool b);          // TU 382: text size [I]

// ---- TU 381 (src/unsorted/tu_0381.cpp, o55-ghud-2): colour transform helpers ------------------
// Lanes m[1..4] hold a colour (packed / unpacked by 0x31aa10 / 0x31aa60) [V].

// Four-float colour returned through sret (non-trivial) but only 4-byte aligned: the image copies
// it with vmovups to the sret slot (0x31aab8) and from a stack temporary (0x31aaf5), where a
// 16-byte-aligned Unk_Vec4 compiles to vmovaps [V].  Name UNRESOLVED.  sub_031aac0 above keeps its
// Unk_Vec4 parameter (declared by o55-gmenu-2); its source is probably this type (UNRESOLVED).
struct Unk_MenuColor
{
    float m[4];
    Unk_MenuColor() {}
    Unk_MenuColor(float r, float g, float b, float a) { m[0] = r; m[1] = g; m[2] = b; m[3] = a; }
    Unk_MenuColor(const Unk_MenuColor& o) { m[0] = o.m[0]; m[1] = o.m[1]; m[2] = o.m[2]; m[3] = o.m[3]; }
};

Unk_MenuColorXform sub_031a9d0();                                                   // 0x31a9d0 default, by value [V sret]
uint32_t sub_031aa10(const Unk_MenuColorXform* p);                                  // 0x31aa10 m[1..4] -> 8:8:8:8 [V]
Unk_MenuColorXform* sub_031aa60(Unk_MenuColorXform* pDst, uint32_t c);              // 0x31aa60 8:8:8:8 -> m[1..4] [V]
Unk_MenuColor sub_031aab0(const Unk_MenuColorXform* p);                                // 0x31aab0 m[1..4] [V sret]
Unk_MenuColorXform* sub_031aae0(Unk_MenuColorXform* pDst, uint32_t id, float f);    // 0x31aae0 m[1..4] = sub_0374850(id, f) [V]
Unk_MenuColorXform sub_031ab10(const Unk_MenuColorXform* a, const Unk_MenuColorXform* b,
                               float t);                                            // 0x31ab10 blend [V sret]

// Colour transform animated from m_from to m_to (TU 381).  Control embeds one at +0x20 (the
// constructor 0x338150 calls sub_031ad50 on this + 0x20, 0x3383a0 calls sub_031ad30 on it) [V];
// Control::m_20 / m_48 / m_70 above are its m_from / m_to / m_t.  Role [I].
struct Unk_MenuColorAnim
{
    Unk_MenuColorXform m_from;   // +0x00 [V]
    Unk_MenuColorXform m_to;     // +0x28 [V]
    float              m_t;      // +0x50 [V] 0..1 progress [I]
    float              m_rate;   // +0x54 [V] 1 / duration [V 0x31ae8b]
    int32_t            m_curve;  // +0x58 [V] 0..5, selects the easing (switch 0x31adbe)

    void sub_031ad30(float dt);                                                     // 0x31ad30 advance
    void sub_031ad50(const Unk_MenuColorXform* pTarget, int curve, float duration);  // 0x31ad50 start
    Unk_MenuColorXform sub_031aec0() const;                                         // 0x31aec0 current [V sret]
    float sub_031af80(int curve) const;                                             // 0x31af80 eased m_t
};

float sub_0338110();                                    // TU 388: default animation duration [I] (InitControlSettings, then g_151b7f8 +0xc0) [V]
Unk_MenuColor sub_0374850(uint32_t id, float scale);     // TU 390: colour looked up by id, lane 3 * scale [V sret]
// ---- render-82 (callees of tu_0615.cpp 0x61d580) ----
// TU 382 (no path, not reconstructed) 0x31c850: draws `text` through the menu host (g_158d680
// +0x10) with a colour transform into the 4-float rect; mode 1 / 2 add flag 2 / 8 to `flags`,
// b / c / d add 4 / 0x20 / 0x40; pBox +0x08 is tested against 0 [V 0x31c850..0x31c8fe].  Roles
// UNRESOLVED.
void sub_031c850(void* pMh, void* pBatch, const Unk_MenuColorXform* pXform, const char* text, const float* pRect,
                 int32_t mode, int32_t a, uint8_t flags, const float* pBox, bool b, bool c, bool d);
// menudatasource.cpp (TU 383) 0x31e190: vsnprintf into a 0x400-byte static buffer (g_1590270),
// returned [V].
const char* sub_031e190(const char* fmt, ...);
// Parameter block of sub_031cd10 (render.h) as two callers fill it [V 0x6324fb, 0x61dd87].  The
// word +0x10 is the third of the four words at +0x08 (a rank at 0x61ddb0).  Roles UNRESOLVED.
struct Unk_031cd10Params
{
    uint32_t m_00;      // 0x14 / 0x2c
    uint32_t pad_04;    // not written
    int32_t  m_08[4];
    uint32_t m_18;      // 0
    int32_t  m_1c;      // -1
    uint32_t m_20;      // 0
    int32_t  m_24;      // -1
    float    m_28;      // 1.0
};
// ---- end render-82 ----


// menuhost.cpp (TU 380) 0x314600, on g_158d680: *(u64*)(p + 8) has a non-zero low half and a zero
// high half.  Role UNRESOLVED.  (play-10)
bool sub_0314600(void* pMenuHost);

#endif // UNK_GAME_MENU_H
