// tu_0623.cpp
//
// TU 623 (0x63d250..0x646f45, 45 functions).  Reconstruction by render-51 (module game/render).
// No source-path string: the only path in the TU is the inlined
// "../../shared/src\ndlib/render/gui/hud-draw-queue.h" (PushItem asserts), so the file stays in
// src/unsorted.  It sits right after hud-misc.cpp (TU 622, render-46) and holds the hud element
// stored at Unk_GameHud +0x580 (hud.cpp, TU 606): constructor 0x63d250 (vtable 0x14c8490, class
// Unk_14c8490 in unk/render.h; field view Unk_HudElem580) and the setters hud.cpp forwards to.
//
// Reconstructed here (27): the constructor 0x63d250, vf_10 0x63d650, the vtable stubs 0x646f30 /
// 0x646f40 / 0x63db00 / 0x644170, vf_38 0x63d490, the hud.cpp setters 0x63d620, 0x644bf0, 0x646b70,
// 0x646c70, 0x646db0, 0x646e90, the draw helpers 0x63db10 (timer / counter caption), 0x644a10
// (rotating quad), 0x644c70 (message text fade callback), and the small helpers 0x63d580,
// 0x63d610, 0x63d630, 0x63f510, 0x644180, 0x6441d0, 0x6449b0, 0x644bc0, 0x644c50, 0x645a20, 0x646920.
// Not reconstructed (left open, not claimed): 0x640d10 (11178 bytes, over 8 KB); 0x63d830 (709,
// net / in-game-store calls 0x3edb40, 0x389020, 0x6bf260, 0x404e50, 0x403e50, ... whose objects
// have no layout); 0x63de70 (5791), 0x63f580 (vf_18, 1107), 0x63fc70, 0x640210, 0x6438c0, 0x643d00,
// 0x644e10, 0x6454e0, 0x645a70: draw code over the net player tracker / team info / player objects
// (GetMeNetPlayerTracker, GetTeamInfo, GetPlayer, sub_0384e30 ...) whose fields are not
// established; 0x644210 (no direct caller; fills a >= 0x31-byte output record from two vector
// transforms and tracker queries 0x381bf0 / 0x382020 / 0x388a00 / 0x388ac0, record layout unknown);
// 0x63f9e0 (builds a 0xb0-byte record for sub_0bae030 with callback 0x644c50), 0x63fb30,
// 0x644460 (takes a 0x38-byte record by value), 0x6448d0, 0x646930 (SpawnProcess, record layout
// unknown), 0x646a10 (two sub_0af6c00 calls with vector arguments): not reached.
#include <stddef.h>
#include <stdint.h>
#include <string.h>            // strncpy
#include <math.h>              // sinf / cosf (_FSin)

#include "unk/process.h"       // U32, Process, sub_0a7f180
#include "unk/render.h"        // Unk_14c8490, Unk_HudElem580, sub_0af54e0, Unk_HudTexRef
#include "unk/script.h"        // LookupPointer
#include "unk/startup.h"       // g_156a480
#include "unk/game-ai.h"       // GetPlayer
#include "unk/sfx-process.h"   // sub_07033f0
#include "unk/text.h"          // sub_0be50f0, g_1a89460
#include "unk/movie.h"         // sub_0bac160, Unk_NdTextRun
#include "unk/corelib-math.h"  // sub_0c6ee60
#include "unk/game-net.h"      // g_15d5d40, g_15c3b60, GetMeNetPlayerTracker, sub_0384e30, ...

// 0x63d830 (this TU, not reconstructed): reads no argument register [abi]; slot +0x10 tail-calls it
// with rdi clobbered.
void sub_063d830();

// @func 0x0063d250
// Called by ReadConfigFile (hud.cpp 0x611f10).  Writes the base words (m_08 = -1, m_0c = 1,
// m_10 = m_14 = 0 from rodata 0x10fdea0; m_08 is overwritten with 0x8000 at the end), the colour
// +0x30 = (1, 1, 1, 1), constructs +0x40 (0x61e010), eight 0x50-byte records at +0x7f0 (zero,
// (1, 0, 0, 0), 1.0), clears +0xa64 .. +0xae3, gives the five icon references at +0xaf4 their
// empty value {0, 0, -1}, clears +0xb30 / +0xb70 (0x20 bytes each) and the words the message and
// entry setters use.
Unk_14c8490::Unk_14c8490()
{
    uint8_t* p = (uint8_t*)this;
    m_08 = 0xffffffff;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    *(int32_t*)(p + 0x1c) = 0;
    const Unk_Vec4f one = {{1.0f, 1.0f, 1.0f, 1.0f}};
    *(Unk_Vec4f*)(p + 0x30) = one;
    sub_061e010(p + 0x40);
    for (int k = 0; k < 8; ++k) {   // INFERRED loop: eight unrolled copies (stride 0x50)
        uint8_t* r = p + 0x7f0 + k * 0x50;
        const Unk_Vec4f zero = {{0.0f, 0.0f, 0.0f, 0.0f}};
        const Unk_Vec4f x1 = {{1.0f, 0.0f, 0.0f, 0.0f}};
        *(Unk_Vec4f*)(r + 0x00) = zero;
        *(Unk_Vec4f*)(r + 0x10) = x1;
        *(float*)(r + 0x20) = 1.0f;
    }
    *(int32_t*)(p + 0xa50) = 0;
    memset(p + 0xa64, 0, 0x80);
    *(int32_t*)(p + 0xae4) = 0;
    for (int k = 0; k < 5; ++k) {   // the five Unk_HudTexRef at +0xaf4
        Unk_HudTexRef* r = (Unk_HudTexRef*)(p + 0xaf4 + k * 0xc);
        r->m_words[0] = 0;
        r->m_words[1] = 0;
        r->m_index = 0xffffffff;
    }
    memset(p + 0xb30, 0, 0x20);
    memset(p + 0xb70, 0, 0x20);
    *(int32_t*)(p + 0xfb4) = 0;
    *(int32_t*)(p + 0xfc0) = 0;
    *(int32_t*)(p + 0xfe0) = 0;
    *(int32_t*)(p + 0xfe4) = 0;
    *(int32_t*)(p + 0xfe8) = -1;
    *(int32_t*)(p + 0x10f0) = 0;
    p[0x10f8] = 0;
    m_08 = 0x8000;
    *(float*)(p + 0xa60) = 0.0f;
    *(int32_t*)(p + 0xfcc) = 0;
    p[0xfc4] = 0;
    *(int32_t*)(p + 0xfc8) = 0;
}

// The five icon references and the 0x80 cleared bytes at +0xaf4 of the element (also written out
// of line by 0x63d580).  INFERRED helper: the image inlines the same sequence in 0x63d490.
static inline void Tu623_ResetIcons(uint8_t* p)
{
    *(Unk_HudTexRef*)(p + 0x00) = sub_0af54e0(0x90030811, 0);
    *(Unk_HudTexRef*)(p + 0x0c) = sub_0af54e0(0xa8fe5dab, 0);
    *(Unk_HudTexRef*)(p + 0x18) = sub_0af54e0(0x799cf8d0, 0);
    *(Unk_HudTexRef*)(p + 0x24) = sub_0af54e0(0x8cd27702, 0);
    *(Unk_HudTexRef*)(p + 0x30) = sub_0af54e0(0x0c1c72e0, 0);
    memset(p + 0x3c, 0, 0x80);
}

// @func 0x0063d490
// Slot +0x38: resets the icons at +0xaf4 (see Tu623_ResetIcons) and the words +0xfb4, +0xfcc,
// +0xfc8, +0xfb0 and the bytes +0xfc4, +0x10f8.
void Unk_14c8490::vf_38()
{
    uint8_t* p = (uint8_t*)this;
    Tu623_ResetIcons(p + 0xaf4);
    *(int32_t*)(p + 0xfb4) = 0;
    *(int32_t*)(p + 0xfcc) = 0;
    p[0xfc4] = 0;
    *(int32_t*)(p + 0xfc8) = 0;
    p[0x10f8] = 0;
    *(int32_t*)(p + 0xfb0) = 0;
}

// @func 0x0063d580
// Out-of-line copy of the icon reset (no callers in the database).
void sub_063d580(void* p)
{
    Tu623_ResetIcons((uint8_t*)p);
}

// @func 0x0063d610
// Clears the qword at +0x400 (no callers in the database; object type unknown).
void sub_063d610(void* p)
{
    *(uint64_t*)((uint8_t*)p + 0x400) = 0;
}

// @func 0x0063d620
// Element +0x580: clears the entry count +0xfb0 of the 0x20-byte entries filled by 0x646db0
// (tail-called by hud.cpp 0x6102f0 / 0x6105d0).
void sub_063d620(Unk_HudElem580* p)
{
    *(int32_t*)((uint8_t*)p + 0xfb0) = 0;
}

// @func 0x0063d630
// LookupPointer(0x9353ed16) +0x78 (called by 0x61e200).
void* sub_063d630()
{
    return *(void* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78);
}

// File-local overlay: the three 0x10-byte records at player object +0x25b4 that slot +0x10
// shifts down (fields copied one by one in the image [V 0x63d765..0x63d7fd]); roles UNRESOLVED.
struct Tu623_QueueRec
{
    uint32_t m_00;
    uint16_t m_04;
    uint16_t pad_06;
    int32_t  m_08;      // non-zero: record in use
    uint8_t  m_0c;
    uint8_t  pad_0d[3];
};

// @func 0x0063d650
// Slot +0x10.  Only in network games (g_15dee08 +0x32): sub_03ee260 on the net manager,
// sub_061e200 on +0x40, ORs 0xe0000 (when g_15d5d40 +0x57a8 is set) and m_08 into the current
// hud's m_08, moves the fade +0xa60 by (sub_0612930 ? -8 : 2) * g_156a480 +0x138 within 0..1, and
// pops the first of the three records at player +0x25b4 once its time (stamp +0x26c0, 1/300 s)
// passes (LookupPointer(0x9353ed16) +0x78) +0x10c, stamping the next one; then 0x63d830.
void Unk_14c8490::vf_10()
{
    uint8_t* p = (uint8_t*)this;
    if (g_15dee08[0x32] == 0)
        return;
    sub_03ee260(g_15d5d40);
    sub_061e200(p + 0x40);
    Unk_GameHud* pHud = g_15ffd00;
    uint32_t mask = pHud->m_08;
    if (*(const int32_t*)(g_15d5d40 + 0x57a8) != 0) {
        mask |= 0xe0000;
        pHud->m_08 = mask;
    }
    pHud->m_08 = mask | m_08;
    const float fade = *(const float*)(p + 0xa60);
    const float rate = sub_0612930(pHud) ? -8.0f : 2.0f;   // rodata 0x10fe2a4 / 0x10fe2a8
    float v = rate * *(const float*)((const uint8_t*)g_156a480 + 0x138) + fade;
    v = v > 0.0f ? v : 0.0f;
    v = v < 1.0f ? v : 1.0f;
    *(float*)(p + 0xa60) = v;

    const uint8_t* pG = (const uint8_t*)LookupPointer(0x9353ed16);
    uint8_t* pObj = *(uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    Tu623_QueueRec* q = (Tu623_QueueRec*)(pObj + 0x25b4);
    int32_t* pStamp = (int32_t*)(pObj + 0x26c0);
    if (q[0].m_08 != 0) {
        const int32_t t = *pStamp;
        if (t == 0) {
            *pStamp = *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
        } else {
            const float age = (float)(*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) - t) / 300.0f;
            if (age > *(const float*)(*(const uint8_t* const*)(pG + 0x78) + 0x10c)) {
                for (int i = 0; i < 2; ++i) {
                    q[i].m_04 = q[i + 1].m_04;
                    q[i].m_00 = q[i + 1].m_00;
                    q[i].m_08 = q[i + 1].m_08;
                    q[i].m_0c = q[i + 1].m_0c;
                }
                q[2].m_08 = 0;
                *pStamp = 0;
                if (q[0].m_08 != 0)
                    *pStamp = *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
            }
        }
    }
    sub_063d830();
}

// @func 0x0063db00
// Slot +0x20: empty.
void Unk_14c8490::vf_20(void* p)
{
    (void)p;
}

// @func 0x0063db10
// Called by slot +0x18 with the window context: sets the hud's display window (SetDisplayWindowAspect
// (pWin, true, 1, 0, 400)) and draws the caption +0xfd0 in text box C +0x28 (C = LookupPointer(
// 0x9353ed16) +0x78): with count +0xfd4 >= 0 as "%s\n%d/%d" (+0xfd8 >= 0) or "%s\n%d"; else, with
// a time +0xfdc >= 0, the sprite C +0x20 and "%s\n%i:%02i" (minutes mod 60, seconds mod 60) tinted
// from white towards (1, 0, 0) over the last 0.3 of each second, with sound 0x66c2e047 spawned when
// the fraction plus g_156a480 +0x60 passes 1 (both only while the seconds are at most C +0x88);
// else "%s" when +0xfd0 is set.  Then resets +0xfd0 = 0, +0xfdc = -1, +0xfd4 = -1.
void sub_063db10(Unk_14c8490* pElem, Unk_WindowContext* pWin)
{
    uint8_t* p = (uint8_t*)pElem;
    g_15ffd00->SetDisplayWindowAspect(pWin, true, 1, 0, 400.0f);
    const uint8_t* pC = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x78);
    if (*(const int32_t*)(p + 0xfd4) >= 0) {
        const Unk_NdHudTextBox* pBox = *(const Unk_NdHudTextBox* const*)(pC + 0x28);
        const uint32_t id = *(const uint32_t*)(p + 0xfd0);
        if (*(const int32_t*)(p + 0xfd8) >= 0) {
            Unk_HudVec2 zero = {0.0f, 0.0f};
            const char* s = sub_0be50f0(&g_1a89460, id);
            sub_0af5c70(pBox, &zero, 1.0f, "%s\n%d/%d", s, *(const int32_t*)(p + 0xfd4), *(const int32_t*)(p + 0xfd8));
        } else {
            Unk_HudVec2 zero = {0.0f, 0.0f};
            const char* s = sub_0be50f0(&g_1a89460, id);
            sub_0af5c70(pBox, &zero, 1.0f, "%s\n%d", s, *(const int32_t*)(p + 0xfd4));
        }
    } else if (*(const float*)(p + 0xfdc) >= 0.0f) {
        Unk_HudVec2 zero = {0.0f, 0.0f};
        sub_0af69d0(NULL, *(Unk_NdHudSprite* const*)(pC + 0x20), &zero, 1.0f);
        const float f = *(const float*)(p + 0xfdc);
        const int32_t secs = (int32_t)f;
        const float frac = f - floorf(f);
        if ((uint32_t)secs <= *(const uint32_t*)(pC + 0x88) &&
            frac + *(const float*)((const uint8_t*)g_156a480 + 0x60) > 1.0f) {
            alignas(16) uint8_t info[0x220];
            sub_07033f0(info, 0x66c2e047, 0);
            sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        }
        float t = 0.0f;
        if ((uint32_t)secs <= *(const uint32_t*)(pC + 0x88)) {
            t = (frac + -0.7f) / 0.3f;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            t = t + (1.0f - t) * 0.0f;
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
        }
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        const Unk_Vec4f tint = {{t * 0.0f + 1.0f, 1.0f - t, 1.0f - t, t * 0.0f + 1.0f}};
        const Unk_NdHudTextBox* pBox = *(const Unk_NdHudTextBox* const*)(pC + 0x28);
        Unk_HudVec2 zero2 = {0.0f, 0.0f};
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(p + 0xfd0));
        const int32_t mins = secs / 60;
        sub_0af6470(pBox, &zero2, &tint, 1.0f, "%s\n%i:%02i", s, mins % 60, secs % 60);
    } else if (*(const uint32_t*)(p + 0xfd0) != 0) {
        const Unk_NdHudTextBox* pBox = *(const Unk_NdHudTextBox* const*)(pC + 0x28);
        Unk_HudVec2 zero = {0.0f, 0.0f};
        const char* s = sub_0be50f0(&g_1a89460, *(const uint32_t*)(p + 0xfd0));
        sub_0af5c70(pBox, &zero, 1.0f, "%s", s);
    }
    *(uint32_t*)(p + 0xfd0) = 0;
    *(float*)(p + 0xfdc) = -1.0f;
    *(int32_t*)(p + 0xfd4) = -1;
}

// @func 0x0063f510
// True when player `index` exists and sub_0a7f180(player, 0x3494d726) holds, or when its net
// player tracker exists, passes sub_0384e30 and g_1598b28 [index] is set.  Roles UNRESOLVED.
bool sub_063f510(int32_t index)
{
    Character* pPlayer = GetPlayer(index);
    if (pPlayer != NULL && sub_0a7f180((const Process*)pPlayer, 0x3494d726))
        return true;
    Unk_NetPlayerTracker* t = GetMeNetPlayerTracker(g_15d5d40, index);
    if (t != NULL && sub_0384e30(t) && g_1598b28[(int64_t)index] != 0)
        return true;
    return false;
}

// @func 0x00644170
// Slot +0x28: empty.
void Unk_14c8490::vf_28(void* p)
{
    (void)p;
}

// @func 0x00644180
// cos(x) * cos(3.5 x) (rodata 0x10fe390).  No callers in the database.
float sub_0644180(float x)
{
    const float c = cosf(x * 3.5f);
    return cosf(x) * c;
}

// @func 0x006441d0
// sin(x) * cos(3.5 x) (rodata 0x10fe394).  No callers in the database.
float sub_06441d0(float x)
{
    const float c = cosf(x * 3.5f);
    return sinf(x) * c;
}

// @func 0x006449b0
// Word +0 of entry n of the list at (LookupPointer(0x9353ed16) +0x58) +0x168, linked through
// +0xf0 (entry 1 is the head; n - 1 steps when n >= 2); 0 past the end.  No callers.
uint32_t sub_06449b0(int32_t n)
{
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x58);
    const uint8_t* pE = *(const uint8_t* const*)(pL + 0x168);
    for (int32_t i = n; i >= 2; --i) {
        if (pE == NULL)
            break;
        pE = *(const uint8_t* const*)(pE + 0xf0);
    }
    return pE != NULL ? *(const uint32_t*)pE : 0;
}

// File-local overlay: a 0x84-byte block cleared as a whole by 0x644bc0 (four 32-byte stores and
// one word [V]); its type is UNRESOLVED.
struct Tu623_Block84
{
    uint32_t m_words[0x21];
};

// @func 0x00644a10
// Called by 0x61c240: draws a 100 x 100 quad scaled by `size` and centred on *pPos (rect
// size * (100, 100) at size * (-50, -50)) with texture sub_0af6920(ref) and colour *pColor, after
// setting the textures with the parameter vector (angle01 * 2 pi - pi, timer / 300, 0, 0) through
// sub_0af9830 on a quad state with a NULL batch.  The rect's texcoord corners are not written.
void sub_0644a10(const Unk_HudVec2* pPos, Unk_HudTexRef ref, const Unk_Vec4f* pColor, float size, float angle01)
{
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const Unk_Vec4f params = {{angle01 * 6.2831855f + -3.1415927f,
                               (float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f, 0.0f, 0.0f}};
    Unk_HudTextures tex;
    sub_0af8800(&tex, sub_0af6920(ref), NULL, NULL, NULL);
    if (!sub_0af9830(&state, &tex, &params))
        return;
    Unk_HudRect rect;
    rect.m_x = size * -50.0f;
    rect.m_y = size * -50.0f;
    rect.m_w = size * 100.0f;
    rect.m_h = size * 100.0f;
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};   // rodata 0x10fe1a0
    Unk_HudQuad quad;
    sub_0af8210(&quad, &rect, pPos, pColor, &uv0, &uv1, &white);
    sub_0af9970(&state, &quad, 1.0f);
    sub_0af9ab0(&state, false);
}

// @func 0x00644bc0
// Clears 0x84 bytes.  No callers in the database.
void sub_0644bc0(void* p)
{
    Tu623_Block84 zero = {};
    *(Tu623_Block84*)p = zero;
}

// @func 0x00644bf0
// Element +0x580 +0xa64 (hud.cpp 0x612780): copies the string a (0x80 bytes, terminated at +0x7f),
// stores b at +0x84, the clock word g_156a480 +0x130 at +0x80 and clears +0x88 / +0x8c.  The
// shared declaration says a is not read; it is strncpy's source [V 0x644c02].
void sub_0644bf0(void* p, void* a, uint32_t b)
{
    uint8_t* q = (uint8_t*)p;
    strncpy((char*)q, (const char*)a, 0x80);
    q[0x7f] = 0;
    *(uint32_t*)(q + 0x84) = b;
    *(uint32_t*)(q + 0x80) = g_156a480->field_130;
    *(uint32_t*)(q + 0x88) = 0;
    *(uint32_t*)(q + 0x8c) = 0;
}

// File-local overlay of the text run handed to sub_0bac160 (Unk_NdTextRun, opaque in unk/movie.h).
// The copy in 0x644c70 takes +0x00..+0x43, the four 16-byte rows at +0x50 and +0x90..+0x95, so the
// rows are a non-trivial vector type as in Unk_HudTextParams (unk/ndlib-gui.h), whose first
// fields this resembles [V 0x644d70..0x644dcc].  INFERRED beyond the touched offsets.
struct Tu623_TextRun
{
    uint8_t  pad_00[0x28];
    uint32_t m_28;          // packed colour; 0x644c70 replaces its low byte
    uint8_t  pad_2c[8];
    uint8_t  m_34;          // bit 2: drawn unchanged by 0x644c70
    uint8_t  pad_35[3];
    void*    m_38;          // user pointer read by the callback 0x644c50
    uint32_t m_40;
    Unk_Vec4 m_rows[4];     // +0x50
    uint32_t m_90;
    uint16_t m_94;
};

float sub_0644c70(uint8_t* pMsg, void* ctx, const Tu623_TextRun* pRun);

// @func 0x00644c50
// Callback stored by 0x63f580 / 0x63f9e0: forwards to 0x644c70(run +0x38, ctx, run) (tail call;
// the result is sub_0bac160's float).
float sub_0644c50(void* ctx, const Tu623_TextRun* pRun)
{
    return sub_0644c70((uint8_t*)pRun->m_38, ctx, pRun);
}

// @func 0x00644c70
// Draws a text run of the message block at element +0xa64 (filled by 0x644bf0): unless run +0x34
// bit 2 is set, t = (g_156a480 +0x130 - block +0x80) / 300 * 4 + block +0x88 * -0.1, the run's
// colour low byte becomes (ramp(t, 0, 1) - ramp(t, 9, 10)) * 255 (sub_0c6ee60), +0x8c keeps the
// largest +0x88 seen, +0x88 counts the calls, and byte +0 is cleared once t passes 10 on the
// call whose count equals that maximum.
float sub_0644c70(uint8_t* pMsg, void* ctx, const Tu623_TextRun* pRun)
{
    if (pRun->m_34 & 4)
        return sub_0bac160(ctx, (const Unk_NdTextRun*)pRun);
    const float t = (float)(int32_t)(g_156a480->field_130 - *(const uint32_t*)(pMsg + 0x80)) / 300.0f * 4.0f +
                    (float)*(const int32_t*)(pMsg + 0x88) * -0.1f;
    const float in = sub_0c6ee60(t, 0.0f, 1.0f);
    const float out = sub_0c6ee60(t, 9.0f, 10.0f);
    const float a = in - out;
    const int32_t n = *(const int32_t*)(pMsg + 0x88);
    int32_t m = *(const int32_t*)(pMsg + 0x8c);
    if (m < n)
        m = n;
    *(int32_t*)(pMsg + 0x8c) = m;
    if (m != 0 && t > 10.0f && n == m)
        pMsg[0] = 0;
    *(int32_t*)(pMsg + 0x88) = n + 1;
    Tu623_TextRun run = *pRun;
    run.m_28 = (run.m_28 & 0xffffff00) | (uint32_t)(int32_t)(a * 255.0f);
    return sub_0bac160(ctx, (const Unk_NdTextRun*)&run);
}

// @func 0x00645a20
// Respawn pool of player `index`: GetRespawnPool when the game type (sub_03ed940) is 2, else the
// word +0x2404 of the 0x24c-byte record `index` of g_15c3b60 (called by 0x344380).
U32 sub_0645a20(U32 index)
{
    if (sub_03ed940(g_15d5d40) == 2)
        return GetRespawnPool(g_15d5d40, index);
    return *(const U32*)(g_15c3b60 + (uint64_t)index * 0x24c + 0x2404);
}

// @func 0x00646920
// Empty; no callers and no table references (arguments UNRESOLVED).
void sub_0646920()
{
}

// @func 0x00646b70
// Element +0x580 +0xaf4 (hud.cpp 0x612c60): finds id a among the eight words +0x5c, or stores it
// in the first zero word, and stamps that slot's word +0x3c [i] with g_156a480 +0x250; nothing
// when all eight are taken by other ids.
void sub_0646b70(void* p, int32_t a)
{
    int32_t* pIds = (int32_t*)((uint8_t*)p + 0x5c);
    int64_t i;
    for (i = 0; i < 8; ++i) {   // eight unrolled copies in the image
        if (pIds[i] == a)
            break;
        if (pIds[i] == 0) {
            pIds[i] = a;
            break;
        }
    }
    if (i == 8)
        return;
    ((int32_t*)((uint8_t*)p + 0x3c))[i] = g_156a480->field_250;
}

// @func 0x00646c70
// As 0x646b70 with the ids at +0x9c and the stamps at +0x7c (hud.cpp 0x612c80).
void sub_0646c70(void* p, int32_t a)
{
    int32_t* pIds = (int32_t*)((uint8_t*)p + 0x9c);
    int64_t i;
    for (i = 0; i < 8; ++i) {   // eight unrolled copies in the image
        if (pIds[i] == a)
            break;
        if (pIds[i] == 0) {
            pIds[i] = a;
            break;
        }
    }
    if (i == 8)
        return;
    ((int32_t*)((uint8_t*)p + 0x7c))[i] = g_156a480->field_250;
}

static inline float Tu623_Clamp01(float x)
{
    x = x > 0.0f ? x : 0.0f;   // maxss
    return x < 1.0f ? x : 1.0f;   // minss
}

// @func 0x00646db0
// Element +0x580 (hud.cpp 0x6127e0): appends a 0x20-byte entry at +0xbb0 (at most 32, count
// +0xfb0): the 16 bytes at a, the colour b packed as bytes r | g << 8 | b << 16 | a << 24 (each
// clamped to 0..1 and times 255; 0 when b is NULL) and f.
void sub_0646db0(Unk_HudElem580* p, void* a, void* b, float f)
{
    uint8_t* q = (uint8_t*)p;
    const int64_t n = *(const int32_t*)(q + 0xfb0);
    if (n > 0x1f)
        return;
    *(Unk_Vec4f*)(q + 0xbb0 + n * 0x20) = *(const Unk_Vec4f*)a;
    uint32_t packed = 0;
    const float* c = (const float*)b;
    if (c != NULL) {
        const int32_t ia = (int32_t)(Tu623_Clamp01(c[3]) * 255.0f);
        const int32_t ir = (int32_t)(Tu623_Clamp01(c[0]) * 255.0f);
        const int32_t ig = (int32_t)(Tu623_Clamp01(c[1]) * 255.0f);
        const int32_t ib = (int32_t)(Tu623_Clamp01(c[2]) * 255.0f);
        packed = (uint32_t)(uint8_t)ir | ((uint32_t)ia << 24) | ((uint32_t)(uint8_t)ig << 8) |
                 ((uint32_t)(uint8_t)ib << 16);
    }
    const int64_t m = *(const int32_t*)(q + 0xfb0);
    *(uint32_t*)(q + 0xbc0 + m * 0x20) = packed;
    *(float*)(q + 0xbc4 + m * 0x20) = f;
    *(int32_t*)(q + 0xfb0) = (int32_t)m + 1;
}

// @func 0x00646e90
// Element +0x580 (hud.cpp 0x612d50): unless a message is up (+0x10f8) with a higher priority
// (+0x10f4 < a), takes the message: priority a, text b (0x100 bytes at +0xff0, terminated at
// +0x10ef), d at +0xfec, the 12 bytes at c at +0xfe0, and end time *e + g_156a480 +0x58 at +0x10f0.
bool sub_0646e90(Unk_HudElem580* p, int32_t a, void* b, void* c, int32_t d, const int32_t* e)
{
    uint8_t* q = (uint8_t*)p;
    if (q[0x10f8] != 0 && *(const int32_t*)(q + 0x10f4) < a)
        return false;
    q[0x10f8] = 1;
    *(int32_t*)(q + 0x10f4) = a;
    strncpy((char*)(q + 0xff0), (const char*)b, 0x100);
    q[0x10ef] = 0;
    *(int32_t*)(q + 0xfec) = d;
    *(uint32_t*)(q + 0xfe8) = *(const uint32_t*)((const uint8_t*)c + 8);
    *(uint64_t*)(q + 0xfe0) = *(const uint64_t*)c;
    *(int32_t*)(q + 0x10f0) = *e + g_156a480->field_58;
    return true;
}

// @func 0x00646f30
// Destructor: empty (the base destructor is declared out of line, see hud-inventory.cpp).
Unk_14c8490::~Unk_14c8490()
{
}
// @func 0x00646f40 sym=_ZN11Unk_14c8490D0Ev
// (D0: operator delete only in the image.)
