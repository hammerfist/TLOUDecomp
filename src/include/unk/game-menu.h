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
// INFERRED role (multiply / add colour terms).  TU 381 (no path).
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
    int32_t   m_6c;          // +0x6c [V] -> item +0xa0, image fitting mode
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
    int32_t   m_fc;          // +0xfc [V 0x307247] fallback count for repeated clips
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
    int32_t            m_a0;        // +0xa0 [V] image fitting mode
    uint32_t           m_a4;        // +0xa4 [V]
    Unk_MenuPair       m_a8;        // +0xa8 [V]
    Unk_MenuPair       m_b0;        // +0xb0 [V]
    int32_t            m_index;     // +0xb8 [V] data index
    float              m_bc;        // +0xbc [V]
    bool               m_c0;        // +0xc0 [V] passed to sub_031ce40 (r8, movzx: a bool)
    int8_t             m_c1;        // +0xc1 [V] signed quarter turns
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
        m_a0 = 0;
        m_a4 = 0;
        m_a8.m[0] = 0; m_a8.m[1] = 0;
        m_b0.m[0] = 0; m_b0.m[1] = 0;
        m_index = 0;
        m_bc = 0.0f;
        m_c0 = false;
        m_c1 = 0;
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
// 0x31a540 clears 0x1c bytes, last float read by 0x349540. [V]
struct Unk_031a540
{
    uint8_t m_00[0x14];
    float m_14; // column width [V 0x355bb0]
    float m_18;
};
struct Unk_031cd10Params;
class Unk_MenuDataSource
{
public:
    uint32_t m_08, m_0c; // [V] copied id and cleared word at 0x34ba90

    virtual int vf_000();
    virtual void vf_008(int value);
    virtual void vf_010();
    virtual void vf_018();   // [V 0x338253] called by ~Control
    virtual void vf_020();
    virtual void vf_028();
    virtual void vf_030(float* fade);
    virtual void vf_038();
    virtual const char* vf_040();
    virtual int vf_048();
    virtual int vf_050();
    virtual const char* vf_058(int a, int b);
    virtual uint32_t vf_060(int index, int column);
    virtual void vf_068();
    virtual Unk_031cd10Params vf_070(int index, uint32_t key);
    virtual uint32_t vf_078(int index, uint32_t key);
    virtual void vf_080();
    virtual void vf_088(int index, uint32_t key, uint32_t value); // [V 0x34db97]
    virtual void vf_090(int oldValue, int newValue);
    virtual void vf_098(int value);
    virtual void vf_0a0(bool active);
    virtual void vf_0a8();
    virtual bool vf_0b0();
    virtual bool vf_0b8(int index);  // [V 0x34b8b0]
    virtual float vf_0c0();
    virtual float vf_0c8();
    virtual float vf_0d0();
    virtual float vf_0d8();
    virtual float vf_0e0();
    virtual bool vf_0e8();
    virtual bool vf_0f0();
    virtual float vf_0f8(int row);
    virtual Unk_031a540 vf_100(int row, int column);
    virtual const char* vf_108(int row, int column);
    virtual Unk_031cd10Params vf_110(int row, int column);
    virtual uint32_t vf_118(int row);
    virtual int vf_120(int row);
    virtual uint32_t vf_128();
    virtual int vf_130();  // [V 0x349540] column count [I]
    virtual bool vf_138();
    virtual uint32_t vf_140(); // [V 0x33a1bf] packed colour
    virtual uint32_t vf_148(int index);
    virtual bool vf_150();
    virtual int32_t vf_158(uint32_t key);  // [V 0x307266] count, negative for fallback
    virtual int  vf_160(uint32_t id, int index);                 // [V 0x30596e] state [I]
    virtual bool vf_168(uint32_t id, int index);                 // [V 0x305a9e]
    virtual bool vf_170(uint32_t key, int* index);  // [V 0x307a64]
    virtual bool vf_178(uint32_t id, int index, bool on);        // [V 0x305ec3]
    virtual bool vf_180(uint32_t key, int index);  // [V 0x3072b3] selectable
    virtual void vf_188(uint32_t id, Unk_MenuDrawItem* pItem);   // [V 0x30576b]
    virtual void vf_190(uint32_t key, int index);  // [V 0x307d26]
    virtual bool vf_198(uint32_t id, int index, int what);       // [V 0x307f2f]
    virtual bool vf_1a0(uint32_t key, int index);  // [V 0x307c87]
};

// Colour transform animated from m_from to m_to (TU 381).  Control embeds one at +0x20 (the
// constructor 0x338150 calls sub_031ad50 on this + 0x20, 0x3383a0 calls sub_031ad30 on it) [V];
// Control offsets +0x20, +0x48 and +0x70 are its m_from / m_to / m_t.  Role [I].
struct Unk_MenuColorAnim
{
    Unk_MenuColorXform m_from;   // +0x00 [V]
    Unk_MenuColorXform m_to;     // +0x28 [V]
    float              m_t;      // +0x50 [V] 0..1 progress [I]
    float              m_rate;   // +0x54 [V] 1 / duration [V 0x31ae8b]
    int32_t            m_curve;  // +0x58 [V] 0..5, selects the easing (switch 0x31adbe)

    // Inline: both transforms constructed, then m_t = 1 before anything else (0x338190, 0x33ccb5,
    // 0x33ccd0) [V].
    Unk_MenuColorAnim() : m_t(1.0f) {}

    void sub_031ad30(float dt);                                                     // 0x31ad30 advance
    void sub_031ad50(const Unk_MenuColorXform* pTarget, int curve, float duration);  // 0x31ad50 start
    // edx is never read by 0x31aec0, but every caller sets it (Control ctor 0x3381ed: 0; 0x3384d0
    // forwards its own flag; all other callers: 1), so the source has a bool parameter.  Name UNRESOLVED.
    Unk_MenuColorXform sub_031aec0(bool flag) const;                                // 0x31aec0 current [V sret]
    float sub_031af80(int curve) const;                                             // 0x31af80 eased m_t
};

bool sub_031e3c0(Unk_MenuDataSource* p);  // TU 383 [V 0x33cd20]
int sub_03203c0(Unk_MenuDataSource* p, int index); // TU 383 [V 0x34b4d0]
int sub_031e3f0(Unk_MenuDataSource* p, int value);  // TU 383 [V 0x33cc70]
bool sub_031e3a0(Unk_MenuDataSource* p);  // TU 383 [V 0x338686] nonempty text

// ---- menucontrol.cpp (TU 388), partial -------------------------------------------

// Object at Control +0x80 (returned by the non-inline getter sub_0338390) [V].
struct Unk_MenuControlSettings
{
    uint8_t  pad_00[0x10];
    uint32_t m_10;           // [V 0x33d6d0]
    uint8_t  pad_14[4];
    int32_t  m_18; // visible row limit [V 0x355f10]
    uint8_t  pad_1c[0x14];
    uint32_t m_30, m_34;     // [V 0x33d6d0]
    uint8_t  pad_38[4];
    uint32_t m_3c; // [V 0x34c23b] dropdown width
    uint8_t  pad_40[0x20];
    uint16_t m_60;           // +0x60 [V 0x30823e] 0xffff / 0 tested
    int16_t  m_62;           // +0x62 [V 0x33869b]
    int16_t  m_64;           // +0x64 [V 0x338f90]
    int16_t  m_66;           // +0x66 [V 0x345e80]
};

// Control [N: __FUNCTION__ 'Control' of the constructor 0x338150, file menucontrol.cpp].
// vtable vt_14ad6e0, 19 slots [V].  Layout from the constructor 0x338150 and the clip control.
class Control
{
public:
    Control(uint32_t id, Unk_MenuDataSource* pDataSource, int a);   // 0x338150
    virtual Unk_MenuColorXform vf_00();                                       // 0x338740
    virtual Unk_MenuColorXform vf_08();                                       // 0x338800
    virtual Unk_MenuColorXform vf_10(const Unk_MenuColorXform* src);                                       // 0x3387a0
    virtual bool vf_18();                                       // 0x2fcb50
    virtual ~Control();                                         // 0x338230 / 0x338270
    virtual void vf_30(void* p);                                // 0x3383a0
    virtual void Draw(Unk_WindowContext* pWin, const Unk_MenuDrawCtx* pCtx);   // 0x3383e0 [N 'Draw' in the clip override]
    virtual void vf_40(const float* rect);                                       // 0x2fcb60
    virtual Unk_MenuSize vf_48(const Unk_MenuDrawCtx* pCtx);   // 0x338630 [V sret]
    virtual void vf_50(bool b);                                 // 0x338a60
    virtual bool vf_58();                                       // 0x338320
    virtual int  vf_60();                                       // 0x36f030
    virtual int  vf_68();                                       // 0x3082b0 (inline, emitted in TU 379)
    virtual bool vf_70();                                       // 0x337640
    virtual bool vf_78();                                       // 0x3390a0
    virtual void vf_80();                                       // 0x2fcbc0
    virtual void vf_88();                                       // 0x2fcbd0
    virtual void vf_90(Unk_WindowContext*, const Unk_MenuDrawCtx*, const Unk_MenuColorXform*, const float*);                                       // 0x339100

    Unk_MenuControlSettings* sub_0338390() const;               // 0x338390 returns m_80

    // menucontrol.h inline accessors: two definitions (assert lines 0xdf and 0xe0) [N].
    Unk_MenuDataSource* GetDataSource();
    Unk_MenuDataSource* GetDataSource() const;

    bool                     m_08;       // +0x08 [V 0x307e44] active [I]
    uint8_t                  pad_09[3];
    float                    m_0c;       // +0x0c [V 0x338710]
    uint32_t                 m_id;       // +0x10 [V] clip page id (LookupPointerOrDefault)
    uint8_t                  pad_14[4];
    Unk_MenuDataSource*      m_pDataSource;   // +0x18 [N assert 'm_pDataSource']
    Unk_MenuColorAnim        m_anim;     // +0x20 [V 0x338150]
    uint8_t                  pad_7c[4];
    Unk_MenuControlSettings* m_80;       // +0x80 [V]
    void*                    m_88;       // +0x88 [V 0x338230, 0x36e790]
    float                    m_90[4];    // +0x90 [V 0x3383e0]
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

// ---- other menu helper TUs ---------------------------------------------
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

float sub_0338110();                                    // TU 388: default animation duration [I] (InitControlSettings, then g_151b7f8 +0xc0) [V]
uint32_t sub_0374930(uint32_t key, uint8_t alpha);
Unk_MenuColor sub_0374850(uint32_t id, float scale);     // TU 390: colour looked up by id, lane 3 * scale [V sret]
// ---- render-82 (callees of tu_0615.cpp 0x61d580) ----
// TU 382 (no path) 0x31c850: draws `text` through the menu host (g_158d680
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
    float    m_20;      // 0, or an angle (menucontrol.cpp 0x338fb0)
    int32_t  m_24;      // -1
    float    m_28;      // 1.0
};
// ---- end render-82 ----


// menuhost.cpp (TU 380) 0x314600, on g_158d680: *(u64*)(p + 8) has a non-zero low half and a zero
// high half.  Role UNRESOLVED.  (play-10)
bool sub_0314600(void* pMenuHost);

void sub_030f3a0(int action);   // TU 380, [V 0x307cc6]
Unk_MenuSize sub_031cf30(void*, const Unk_MenuColorXform*, const Unk_031cd10Params*); // TU 382 [V] sret
struct Unk_WindowContext;

// Menu renderer (TU 382). TU 375 keeps the complete class local. Bind its nonvirtual
// methods by their C++ linkage names until that declaration moves to this header.
extern unsigned char vt_14a7f00[] __asm__("_ZTV11Unk_14a7f10"); // address point +0x10
void sub_02fcc20(void*) __asm__("_ZN11Unk_14a7f1011sub_02fcc20Ev");
void sub_02fd9d0(void*, const char*, bool, uint32_t, uint32_t, float, float, float, float) __asm__("_ZN11Unk_14a7f1011sub_02fd9d0EPKcbjjffff");
void sub_02fdb60(void*, bool) __asm__("_ZN11Unk_14a7f1011sub_02fdb60Eb");
void sub_02fe380(void*) __asm__("_ZN11Unk_14a7f1011sub_02fe380Ev");
void sub_02fe450(void*) __asm__("_ZN11Unk_14a7f1011sub_02fe450Ev");
void sub_02fe540(void*) __asm__("_ZN11Unk_14a7f1011sub_02fe540Ev");
void sub_02fe590(void*) __asm__("_ZN11Unk_14a7f1011sub_02fe590Ev");
void sub_02fe5d0(void*) __asm__("_ZN11Unk_14a7f1011sub_02fe5d0Ev");
void sub_0300e70(void*) __asm__("_ZN11Unk_14a7f1011sub_0300e70Ev");
bool sub_0300f40(const void*) __asm__("_ZNK11Unk_14a7f1011sub_0300f40Ev");
bool sub_0300f50(const void*) __asm__("_ZNK11Unk_14a7f1011sub_0300f50Ev");
void sub_0300f60(void*, void*) __asm__("_ZN11Unk_14a7f1011sub_0300f60EPv");

void sub_02fdc90(void*) __asm__("_ZN11Unk_14a7f1011sub_02fdc90Ev");
void sub_02fe610(void*);
void sub_03729b0(void*);
void sub_0373210(void*);
bool sub_0373940(void*);
bool sub_0373950(void*);
void sub_03739a0(void*, uint32_t);
void sub_0373960(void*);
void sub_0371420(void*);
void sub_03266f0(void*, void*);
void sub_0326700(void*, float, float);
void sub_031bb80(void*);
void sub_031bc70(void*, Unk_WindowContext*);
// Material names used by sub_031b2e0 [V]. Refer to original literals by address.
extern const char g_10cb27b[];
extern const char g_10cb29a[];
extern const char g_10cb2b9[];
extern const char g_10cb2da[];
extern const char g_10cb2fe[];
extern const char g_10cb326[];
extern const char g_10cb353[];
extern const char g_10cb381[];
extern const char g_10cb3a8[];
extern const char g_10cb3cc[];
extern const char g_10cb3f3[];
extern const char g_10cb40f[];
extern const char g_10cb430[];
extern const char g_10cb44c[];


// TU 386 indexed quad geometry [V 0x334980, 0x334ce0]. Data remains in the image.
extern const Unk_HudVec2 g_10cc260[8], g_10cc110[2], g_10cc2a0[8];
extern const int32_t g_10cc3f0[48], g_10cc4b0[8];

// TU 386 menu layout [V] +0x3c measured size, +0x6c written by TU 382 after layout.
struct Unk_032c7a0
{
    Unk_031cd10Params params;
    uint32_t pad_2c;
    const char* text;
    float scale;
    Unk_MenuSize m_size;
    uint32_t pad_44;
    void* texture;
    float fade;
    Unk_MenuRect clip;
    float overflow;
    float m_68;
    float m_6c;
};
static_assert(sizeof(Unk_032c7a0) == 0x70, "layout");
const void* sub_03eb400(uint32_t id); // TU 424 lookup by key, dimensions at +0x1c, +0x20
void sub_032c7a0(Unk_032c7a0*, const Unk_031cd10Params*, const char*, const Unk_MenuSize*,
                 const Unk_MenuRect*, float);
void sub_031c3c0(void*,void*,const Unk_HudVec2*,const Unk_HudVec2*,uint32_t,uint32_t);
void sub_031c650(void*,void*,const Unk_HudVec2*,const Unk_HudVec2*,const Unk_HudVec2*,uint32_t);
void sub_031d6a0(void*,void*,void*,const Unk_HudQuad*);
void sub_031d740(void*,void*,void*,const Unk_HudQuad*);
Unk_MenuColorXform sub_039ef00(const Unk_MenuColorXform*, float, float); // TU 406 [I] animated icon
uint32_t sub_0337960(float alpha);
void sub_039a0d0(void*,void*,uint32_t,const Unk_MenuRect*,float); // TU 405 [I] menu panel
void sub_032d100(Unk_032c7a0*, void*, void*, const Unk_MenuSize*, uint32_t, float);
void sub_031cb10(void*, void*, const Unk_MenuColorXform*, Unk_032c7a0*, const float*, int, int);
void sub_0371380(void*, void*, uint8_t);


// TU 382 outline parameters [V 0x31d7d0].
struct Unk_MenuBorder
{
    uint32_t m_index;
    uint8_t pad_04[12];
    Unk_Vec4f m_color;
    float m_width, m_u, m_scale, m_2c;
};
struct Unk_HudQuad;
struct Unk_031d7d0Point { float x, y, nx, ny; };
void sub_031d7d0(void*, void*, const Unk_MenuBorder*, const Unk_031d7d0Point*, int);
void sub_031daa0(void*, void*, const Unk_MenuBorder*, const Unk_MenuRect*, float);
void sub_031c2b0(void*, void*, uint32_t, const Unk_HudQuad*);


extern uint32_t g_15965b8; // [V] cleared at 0x373d4d

#endif // UNK_GAME_MENU_H
