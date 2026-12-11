// Shared provisional declarations for shared/src/ndlib/render/gui/ (hud-draw-queue.cpp TU 1286,
// hud-quad.cpp TU 1290, and the TU 1361 / 1363 drawing helpers the queue dispatches to).
// NOT an original header.  Owner: o55-rnd-7.  Others may append; do not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text
// (assert text, function-name strings), [I] inferred.
#ifndef UNK_NDLIB_GUI_H
#define UNK_NDLIB_GUI_H

#include <stddef.h>
#include <stdint.h>

#include "unk/memory.h"     // HeapArena
#include "unk/simd-vec.h"   // Unk_Vec4
#include "unk/render.h"     // Unk_WindowContext, Unk_GfxContext

// ---- hud-draw-queue.cpp (TU 1286) ------------------------------------------------------------
// HudDrawQueue [N: assert text 'HudDrawQueue is out of space', 'Unknown HudDrawQueue::Item
// encountered', marker name "HudDrawQueue"].  Items are allocated from an arena and kept in a
// circular doubly linked list whose sentinel is the queue's +0x70 node.

// Unk_HudListNode {m_next +0x00, m_prev +0x08} [V 0xaf0b89, 0xaf0b8c]: declared in unk/render.h.

// HudDrawQueue::Item [N 'HudDrawQueue::Item'] header; the type (0x3039..0x3046) selects the
// payload that follows at +0x14 (switch in Draw, 0xaf0fb4) [V].
struct Unk_HudDrawItem : Unk_HudListNode {
    uint32_t m_type;           // +0x10 [V]
};

// Text parameters copied into a text item (0xa8 bytes) [V 0xaf0af4..0xaf0b75].  The default
// constructor's values are stored before the copy [V 0xaf0a4e..0xaf0ae3].  The copy skips
// +0x44..+0x4f (padding before the 16-byte aligned rows), so the rows are a non-trivial type.
struct Unk_HudTextParams {
    float    m_00[2];          // +0x00 not set by the constructor; position x, y [V nd-hud.cpp 0xaf4a3f] (render-8: was uint8_t[8])
    float    m_08[4];          // +0x08 [V] {0, 0, 0, -1}
    float    m_18;             // +0x18 [V] 0; stored as float by nd-hud.cpp 0xaf4c23 (render-8: was uint32_t)
    float    m_1c;             // +0x1c [V] -1.0
    float    m_20[2];          // +0x20 not set by the constructor; scale x, y [V 0xaf4a67] (render-8: was part of uint8_t[0xc])
    uint32_t m_28;             // +0x28 packed colour, -1 = white [V 0xaf49c4, 0xaf4dbc] (render-8)
    float    m_2c;             // +0x2c [V] 1.0
    uint32_t m_30;             // +0x30 not set by the constructor; 1 in nd-hud.cpp [V 0xaf4a5a] (render-8: was uint8_t[4])
    uint32_t m_34;             // +0x34 [V] 0
    uint64_t m_38;             // +0x38 [V] 0
    uint32_t m_40;             // +0x40 [V]
    Unk_Vec4 m_rows[4];        // +0x50 [V] identity rows (a 4x4 matrix [I])
    float    m_90;             // +0x90 [V] 1.0
    float    m_94[4];          // +0x94 [V] 0; +0x94 / +0x98 box width / height, read back after drawing [V 0xaf4af0] (render-8: was uint32_t)
    uint32_t m_a4;             // +0xa4 [V] 0

    Unk_HudTextParams()
    {
        m_08[0] = 0.0f;
        m_08[1] = 0.0f;
        m_08[2] = 0.0f;
        m_08[3] = -1.0f;
        m_18 = 0;
        m_1c = -1.0f;
        m_2c = 1.0f;
        m_34 = 0;
        m_38 = 0;
        m_rows[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        m_rows[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        m_rows[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        m_rows[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        m_90 = 1.0f;
        m_94[0] = 0;
        m_94[1] = 0;
        m_94[2] = 0;
        m_94[3] = 0;
        m_a4 = 0;
    }
};

// Range handed to the Draw entry points (0x19 bytes used, returned through sret) [V 0xaf1200].
struct Unk_HudDrawList {
    Unk_HudListNode* m_first;   // +0x00 [V] first item; the list is NULL-terminated
    Unk_HudListNode* m_08;      // +0x08 [V] queue +0x80 (marker 0x3043 position)
    Unk_HudListNode* m_10;      // +0x10 [V] queue +0x88 (marker 0x3044 position)
    uint8_t          m_18;      // +0x18 [V] 0
};

class Unk_HudDrawQueue {
public:
    Unk_HudDrawQueue();                                                  // 0xaf0960
    void Init(void* pMem, uint32_t size);                                // 0xaf09a0 [I name]
    void PushDrawGameTextItem(const Unk_HudTextParams* pParams, const char* text);         // 0xaf09b0 [N]
    void PushDrawGameTextSimpleItem(const Unk_HudTextParams* pParams, const char* text);   // 0xaf0bb0 [N]
    void sub_0af0db0();                                                  // 0xaf0db0 marker 0x3043
    void sub_0af0e90();                                                  // 0xaf0e90 marker 0x3044
    Unk_HudDrawList sub_0af1200();                                       // 0xaf1200 take the list
    void sub_0af1240();                                                  // 0xaf1240 reset

    uint8_t          m_00;       // +0x00 [V] 0
    uint8_t          pad_01[0xf];
    HeapArena        m_arena;    // +0x10 [V] 0x60 bytes
    Unk_HudListNode  m_list;     // +0x70 [V] sentinel
    Unk_HudListNode* m_80;       // +0x80 [V] list tail after marker 0x3043
    Unk_HudListNode* m_88;       // +0x88 [V] list tail after marker 0x3044
};
extern Unk_HudDrawQueue g_181db90;   // [V] built by TU 1286's static initialiser

void sub_0af0f70(Unk_WindowContext* pWin, Unk_HudListNode* pFirst);     // 0xaf0f70 HudDrawQueue Draw [N 'Draw']
void sub_0af1190(Unk_WindowContext* pWin, const Unk_HudDrawList* pList);
void sub_0af11a0(Unk_WindowContext* pWin, const Unk_HudDrawList* pList);
void sub_0af11e0(Unk_WindowContext* pWin, const Unk_HudDrawList* pList);
void sub_0af1270(void* p);   // 0xaf1270 empty; callers pass a stack object [V 0x58f4]
void sub_0af1280(void* p);   // 0xaf1280 empty; same object as sub_0af1270 [V 0x5964]

// ---- hud-quad.cpp (TU 1290), not reconstructed.  Payload pointers point into the item. ----
bool sub_0af8810(Unk_WindowContext* pWin, const void* pItem18, const void* pClip);   // returns false to skip [I]
void sub_0af8d40(Unk_WindowContext* pWin, const void* pItem20, float f);
void sub_0af90f0(Unk_WindowContext* pWin, const void* pItem18, const void* pItem38, uint32_t a);

// ---- other callees of Draw (paths unknown unless named), not reconstructed.  Roles [I]. ----
void sub_0bae030(const Unk_HudTextParams* pParams, const char* text);          // TU 1361 draw text
void sub_0badec0(const Unk_HudTextParams* pParams, const char* text);          // TU 1361 draw simple text
void sub_0bada70(Unk_WindowContext* pWin, uint32_t a, uint32_t b, const char* fmt, float x, float y,
                 float c, float d, ...);                                       // TU 1361 debug text
void sub_0bac140(Unk_WindowContext* pWin);                                     // TU 1361
void sub_0ba9d50(Unk_WindowContext* pWin);                                     // TU 1359
extern uint8_t g_1a7bc48[];
void sub_0ba6370(void* pObj, Unk_WindowContext* pWin);                         // TU 1353
void sub_0bb3850(Unk_WindowContext* pWin, void* p, const void* a, const void* b, const void* c,
                 const void* d, float f);                                      // TU 1363
extern uint8_t g_1a74350[];   // const-buffer-mgr.cpp object (via relro slot 0x1512a60)
void sub_0b63030(uint8_t* pObj, Unk_GfxContext* pCtx, const void* p, void* q, bool b);   // TU 1328
// ndgi-orbis-device-context.cpp (TU 1312) thunks: GPU debug marker push / pop [I].
void sub_0b32ad0(Unk_GfxContext* pCtx, const char* name);
void sub_0b32ae0(Unk_GfxContext* pCtx);

// ---- render-55: TU 1287 (src/unsorted/tu_1287.cpp), the subtitle display ----
// g_181dc20 (extern in unk/movie.h).  Type name UNRESOLVED; roles [I] from the code.  The TU 1288
// message object follows at +0x144 (unk/movie.h sub_0af32a0); its size is not proven here.
// languagemanager.cpp still has a file-local view (+0x140 only); it may switch to this one.
struct Unk_SubtitleSlot {          // 0x1c bytes, queued line [V 0xaf186d stride]
    uint32_t m_sid;                // +0x00 [V] text id (subtitles db, then common db); 0 = free
    bool     m_04;                 // +0x04 [V] text has a "|!" tag (slots without it are purged by sub_0af1ca0)
    uint8_t  pad_05[3];
    float    m_08;                 // +0x08 [V] delay in seconds ("|@" value / 29.97); counts down
    float    m_0c;                 // +0x0c [V] duration argument of sub_0af1550
    int32_t  m_10;                 // +0x10 [V] character offset of the next part
    int32_t  m_14;                 // +0x14 [V] argument 3 of sub_0af1550 (0: text is flattened and split)
    int32_t  m_18;                 // +0x18 [V] argument 4 of sub_0af1550
};
struct Unk_SubtitleLine {          // 0x20 bytes, line on screen [V 0xaf23bf ymm copy]
    uint32_t m_sid;                // +0x00 [V]
    float    m_04;                 // +0x04 [V] time left (seconds)
    float    m_08;                 // +0x08 [V] counts down
    float    m_0c;                 // +0x0c [V] counts down
    float    m_10;                 // +0x10 [V] y offset, eased towards (count - 1 - i) * 35
    int32_t  m_14;                 // +0x14 [V] character offset into the text
    int32_t  m_18;                 // +0x18 [V] characters shown (0: to the end)
    bool     m_1c;                 // +0x1c [V] slot m_18 != 0; text params m_34 = !m_1c
    bool     m_1d;                 // +0x1d [V] text flattened (slot m_14 == 0)
    bool     m_1e;                 // +0x1e [V] slot m_04
    uint8_t  pad_1f;
};
struct Unk_181dc20 {
    Unk_SubtitleSlot m_slots[8];   // +0x000 [V] sorted by m_08
    Unk_SubtitleLine m_lines[2];   // +0x0e0 [V]
    int32_t  m_lineCount;          // +0x120 [V]
    int32_t  m_124;                // +0x124 [V] clock tick (sub_0af1e10); unflagged slots purged for 600 ticks
    bool     m_128;                // +0x128 [V] draws even when m_140 == 0
    uint8_t  pad_129[3];
    float    m_12c;                // +0x12c [V] x (300)
    float    m_130;                // +0x130 [V] base y (620)
    float    m_134;                // +0x134 [V] maximum width (680)
    float    m_138;                // +0x138 [V] text scale (1.0; 0.9 or 0.85 while drawing)
    int32_t  m_13c;                // +0x13c [V] registered setting (sub_0bcba40, sub_0bca5c0 id 0xe8ac10f8)
    int32_t  m_140;                // +0x140 [V] subtitles enabled (languagemanager.cpp sets 1)
};
// Draw callback: sub_0bae030 (sub_0af1e80) or the caller's.
typedef void (*Unk_SubtitleDrawFn)(const Unk_HudTextParams* pParams, const char* text);
void     sub_0af14b0(Unk_181dc20* self);                                    // 0xaf14b0 clear (no callers)
void     sub_0af1510(Unk_181dc20* self);                                    // 0xaf1510 init (GameInitInternal)
char*    sub_0af1940(Unk_181dc20* self, uint32_t sid, bool flatten);        // 0xaf1940 copy of the text (new[])
int32_t  sub_0af1a40(Unk_181dc20* self, const char* text, char tag, bool firstOnly, int32_t* pTagLen);   // 0xaf1a40 "|<tag>[-]n|" value
void     sub_0af1ca0(Unk_181dc20* self);                                    // 0xaf1ca0 purge unflagged
void     sub_0af1e10(Unk_181dc20* self);                                    // 0xaf1e10 stamp m_124
void     sub_0af1e80(Unk_181dc20* self);                                    // 0xaf1e80 draw with sub_0bae030
void     sub_0af1e90(Unk_181dc20* self, Unk_SubtitleDrawFn fn);             // 0xaf1e90 update and draw
int32_t  sub_0af2e20(Unk_181dc20* self, const char* text);                  // 0xaf2e20 characters that fit m_134 (0: all)
int32_t  sub_0af3030(Unk_181dc20* self, const char* text);                  // 0xaf3030 word count (8 for NULL)
// sub_0af1550, sub_0af1c30 and sub_0af1e30 are declared in unk/movie.h.
// ---- end render-55 ----

#endif // UNK_NDLIB_GUI_H
