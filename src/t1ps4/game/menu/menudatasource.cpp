// t1ps4/src/game/menu/menudatasource.cpp, TU 383, 0x31e110..0x3266e5.
// 377 of 377 functions. Path and UpdateFade name from assert 0x31ea43. Agent: menu1.
// Repeated vtables are 0x1b8 apart (e.g. address points 0x14a81e8 and 0x14a83a0).
// INFERRED: free functions model virtual overrides. Each +0x10/+0x18 destructor pair
// below is a literal return and an unconditional operator delete tail call respectively.
// UNRESOLVED: concrete derived classes and unused parameters of the virtual slots.

#include "unk/menu-data.h"
#include "unk/game-menu.h"
#include "unk/corelib-memory.h"
#include "unk/script.h"
#include "unk/text.h"
#include "unk/startup.h"
#include "unk/camera.h"
#include "unk/game-net.h"
#include "unk/sfx-process.h"
#include "unk/menu-host.h"
#include "unk/level.h"
#include "unk/save.h"
#include "unk/game-trophy.h"
#include "unk/game-chapters.h"
#include "unk/game-player.h"
#include "unk/ndlib-util.h"
#include "unk/sce-net.h"
#include "unk/msg.h"
#include "unk/state-script.h"
#include "unk/ndlib-io.h"
#include <stdio.h>
#include <string.h>

// INFERRED: byte views for distinct data source layouts sharing a vtable prefix.
template<class T>
static inline T& at(void* p, ptrdiff_t offset)
{
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// External linkage: the original addresses both buffers through a register base (lea; [rbx+0x3ff]),
// the form clang gives a non-static global (src/AGENTS.md, global access form).
char g_1590270[0x400];
char g_1590670[0x400];
static Unk_1590a78 g_1590a78; // direct rip-relative access: internal linkage

static inline float unit(float value)
{
    float positive = value > 0.0f ? value : 0.0f;
    return positive < 1.0f ? positive : 1.0f;
}

static inline float approach(float value, float target, float step)
{
    float limit = step > 0.0f ? step : 0.0f;
    float diff = target - value;
    if (diff < 0.0f)
        return value + (diff > -limit ? diff : -limit);
    return value + (diff < limit ? diff : limit);
}

#define MENU_DATA_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/menu/menudatasource.cpp"

static inline const char* text(uint32_t id)
{
    return sub_0be50f0(&g_1a89460, id);
}

static inline int audioMode()
{
    int a4 = 1;
    if (g_1622210.m_40)
        a4 = g_1622210.m_a4;
    int a8 = 1;
    if (g_1622210.m_40)
        a8 = g_1622210.m_a8;
    return sub_070c310(&g_1622210, a4, a8);
}

// INFERRED: 0x18-byte rows of the table LookupPointer(0x855a9c58). File-local overlay.
struct Unk_855a9c58Row
{
    uint8_t m_00[0x18];
};
struct Unk_855a9c58
{
    int32_t          m_00;   // row count
    int32_t          m_04;
    Unk_855a9c58Row* m_08;
};

static inline void* lookupGroup(int index)
{
    const Unk_855a9c58* table = (const Unk_855a9c58*)LookupPointer(0x855a9c58);
    if (index < 0 || !table || index >= table->m_00)
        return nullptr;
    return &table->m_08[index];
}

static inline bool includeItem(void* item)
{
    if (*at<int*>(item, 0x20) == 4 && sub_0033b40(g_1518510, item))
        return false;
    return !at<bool>(item, 0x18);
}

static inline void selectItem(Unk_1590a78* list, int index)
{
    int count = list->m_208;
    int lower = index < 0 ? 0 : index;
    list->m_04 = lower > count - 1 ? count - 1 : lower;
    // The original uses the unclamped index to obtain the id.
    void* item = index >= 0 && index < count ? list->m_08[index] : nullptr;
    g_1518510[0] = item && !at<bool>(item, 0x18) ? at<uint32_t>(item, 8) : 0;
}

static inline void* visibleItem(int index)
{
    if (index < 0 || index >= g_1590a78.m_208)
        return nullptr;
    void* item = g_1590a78.m_08[index];
    return item && !at<bool>(item, 0x18) ? item : nullptr;
}

static inline void* menuImage(void* out, void* texture)
{
    at<int>(out, 0) = texture ? 3 : 0;
    at<void*>(out, 8) = texture;
    // Q14: three scalar zero stores instead of a 12-byte memset; with the -1 at +0x1c they form the
    // original's single 16-byte constant store.
    at<uint32_t>(out, 0x10) = 0;
    at<uint32_t>(out, 0x14) = 0;
    at<uint32_t>(out, 0x18) = 0;
    at<uint32_t>(out, 0x1c) = 0xffffffff;
    // INFERRED: float. The original keeps this zero a separate dword store; an integer zero would be
    // merged with the -1 at +0x1c.
    at<float>(out, 0x20) = 0.0f;
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = 1.0f;
    return out;
}

static inline void readProgress(float& progress, float& eta)
{
    uint32_t a, b;
    sub_0791780(&a, &b);
    memcpy(&progress, &a, sizeof(a));
    memcpy(&eta, &b, sizeof(b));
}

static inline void* hudImage(void* out, uint32_t id)
{
    Unk_HudTexRef ref = sub_0af54e0(id, 0);
    at<int>(out, 0) = 5;
    at<void*>(out, 8) = nullptr;
    at<uint32_t>(out, 0x10) = 0;
    memcpy((char*)out + 0x14, &ref, 12);
    at<float>(out, 0x20) = 0.0f;
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = 1.0f;
    return out;
}

// @func 0x0031e110
bool sub_031e110(void* p)
{
    if (p) {
        void* info = at<void*>(p, 0xd0);
        if (info && at<uint32_t>(info, 4) == 0x195341cf && at<uint32_t>(info, 0xc)) {
            const void* item = sub_0bc4d50(at<uint32_t>(info, 0xc), at<uint32_t>(g_1524a70.field_00, 0x2f94), nullptr);
            if (item && !(at<uint32_t>(at<void*>(p, 0xd0), 8) & 2)) {
                uint32_t id = at<const uint32_t>(const_cast<void*>(item), 0x18);
                return id != 0xf114b39d && id != 0;
            }
        }
    }
    return false;
}

// @func 0x0031e190
const char* sub_031e190(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_1590270, sizeof(g_1590270), fmt, ap);
    va_end(ap);
    g_1590270[0x3ff] = 0;
    return g_1590270;
}

// @func 0x0031e250
const char* sub_031e250(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_1590670, sizeof(g_1590670), fmt, ap);
    va_end(ap);
    g_1590670[0x3ff] = 0;
    return g_1590670;
}

// Slot +0x098
// @func 0x0031e310
void sub_031e310(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x0a0
// @func 0x0031e320
void sub_031e320(Unk_MenuDataSource* p, bool on)
{
    return;
}

// Slot +0x0b8
// @func 0x0031e330
bool sub_031e330(Unk_MenuDataSource* p)
{
    return true;
}

// @func 0x0031e340
void sub_031e340(char* buf, int size, int value)
{
    sub_0bea390(buf, size, value);
}

// Slot +0x040
// @func 0x0031e350
const char* sub_031e350(Unk_MenuDataSource* p)
{
    uint32_t id = at<uint32_t>(p, 8);
    if (!id)
        return "";
    if (id == 0xbdb14168)
        return " ";
    return sub_0be50f0(&g_1a89460, id);
}

// Slot +0x058
// @func 0x0031e380
const char* sub_031e380(Unk_MenuDataSource* p, int index, int column)
{
    uint32_t id = at<uint32_t>(p, 0xc);
    return id ? sub_0be50f0(&g_1a89460, id) : "";
}

// @func 0x0031e3a0
bool sub_031e3a0(Unk_MenuDataSource* p)
{
    const char* text = p->vf_040();
    return text && *text;
}

// @func 0x0031e3c0
bool sub_031e3c0(Unk_MenuDataSource* p)
{
    int lo = p->vf_048();
    return lo <= p->vf_050();
}

// @func 0x0031e3f0
int sub_031e3f0(Unk_MenuDataSource* p, int value)
{
    int lo = p->vf_048();
    int hi = p->vf_050();
    return lo > value ? lo : hi > value ? value : hi;
}

// @func 0x0031e430
void* sub_031e430(uint32_t id)
{
    return (void*)sub_0bc4820((const Unk_DcMap*)LookupPointer(0x7805beb9), id);
}

// INFERRED: 0x30-byte rows of the table returned by sub_031e430 (count at +0, rows at +8). File-local
// overlay: only this TU reads the rows. Fields by the offsets 0x31e460 and 0x31e550 read.
struct Unk_031e430Row
{
    uint8_t  m_00[8];
    uint32_t m_08;   // id returned by 0x31e550
    uint32_t m_0c;
    uint32_t m_10;
    uint32_t m_14;
    uint32_t m_18;
    uint8_t  m_1c;
    int      m_20;
    int      m_24;   // colour mode
    float    m_28;   // alpha
    uint8_t  m_2c[4];
};

// @func 0x0031e460
void* sub_031e460(void* out, uint32_t id, int index)
{
    memset(out, 0, 0x1c);
    void* list = sub_031e430(id);
    if (index >= 0 && list && index < at<int>(list, 0)) {
        const Unk_031e430Row& row = at<Unk_031e430Row*>(list, 8)[index];
        at<uint32_t>(out, 0) = row.m_10;
        at<uint32_t>(out, 4) = row.m_14;
        at<uint32_t>(out, 0xc) = 0xffffffff;
        at<uint32_t>(out, 8) = row.m_18;
        at<uint8_t>(out, 0x10) = row.m_1c;
        at<float>(out, 0x14) = float(row.m_20);
        uint32_t rgb = 0xffffff;
        switch (row.m_24) {
        case 2:
            at<uint32_t>(out, 0xc) = 0xd0201000;
            // Original falls through, overwriting this colour.
        case 1:
            rgb = 0x808090;
            at<uint32_t>(out, 0xc) = 0xff808090;
        }
        uint32_t alpha = uint32_t(int64_t(row.m_28 * 255.0f + 0.5f));
        at<uint32_t>(out, 0xc) = (alpha << 24) | rgb;
    }
    return out;
}

// @func 0x0031e550
uint32_t sub_031e550(uint32_t id, int index)
{
    void* list = sub_031e430(id);
    if (index < 0 || !list || index >= at<int>(list, 0))
        return 0;
    return at<Unk_031e430Row*>(list, 8)[index].m_08;
}

// Slot +0x040
// @func 0x0031e5a0
const char* sub_031e5a0(Unk_MenuDataSource* p)
{
    uint32_t id = at<uint32_t>(p, 0x10);
    return id ? sub_0be50f0(&g_1a89460, id) : &at<char>(p, 0x14);
}

// Slot +0x030
// @func 0x0031e5c0
void UpdateFade(Unk_MenuDataSource* p, float* fade)
{
    float dt = at<float>(g_156a480, 0x138);
    float target = 0.0f;
    if (sub_0309370(g_158d680)) {
        uint32_t control = sub_02f6c20(sub_0309370(g_158d680));
        uint32_t id = at<uint32_t>(p, 8);
        uint32_t& label = at<uint32_t>(p, 0x10);
        char* buf = &at<char>(p, 0x14);
        uint32_t replacement = 0;
        switch (control) {
        case 0x9eec6123: replacement = 0x00d653cc; break;
        case 0x60e02bb0:
        case 0x905ec3ad:
        case 0xbea3cef1: replacement = 0x7a1d8a02; break;
        case 0x83f14f4f: replacement = 0xfe2c3e0d; break;
        case 0x8f61ac91: replacement = 0x3e40af68; break;
        case 0xa60cc1b9: replacement = 0xa90eb203; break;
        case 0x6a0aa9c2: replacement = 0x38dfd3df; break;
        case 0x3e64088a:
        case 0x7a73188d: {
            if (id != 0x8c795a45)
                break;
            label = 0;
            buf[0] = 0;
            if (!sub_0b28670()) {
                if (control == 0x3e64088a) {
                    snprintf(buf, 0x400, "%s", text(0x4cdae948));
                    target = 1.0f;
                }
                break;
            }
            int mode = at<int>(g_181a770, 0x7fc);
            uint32_t a = 0, b = 0, c = 0;
            if (mode == 0) {
                bool flag = at<int>(g_156a488, 0x2f64) != 0;
                a = flag ? 0xef431dc8 : 0x787efdbd;
                b = flag ? 0xdfac54d3 : 0x25ef15eb;
                c = flag ? 0x5511e0fe : 0x01847f3d;
            } else if (mode == 1) {
                a = at<int>(g_156a488, 0x2f64) ? 0x50310c30 : 0xc70cec45;
                b = 0xd2c0e9d9;
                c = 0x5511e0fe;
            }
            if (!DoesTvSupport4K()) {
                if (b == 0xdfac54d3)
                    b = 0x6fae374c;
                else if (b == 0x25ef15eb)
                    b = 0xe5d26ef5;
            }
            if (mode == 0 || mode == 1) {
                const char* first = text(a);
                const char* second = text(b);
                const char* third = text(c);
                sub_0be51e0(&g_1a89460, buf, 0x400, 0xd7e55a55, first, second, third);
                target = 1.0f;
            }
            break;
        }
        case 0x99efbaa0:
        case 0xe789553e:
        case 0xed9d8ae1:
        case 0x011e2d9b: {
            if (id != 0x09a1d591)
                break;
            const char* set = "mp-levels";
            const char* suffix = "mp";
            if (control == 0xe789553e) {
                auto* cfg = sub_09b0ec0(g_1524a70.field_00);
                set = (at<uint8_t>(cfg, 0x1cc) & 8) ? "world-mall" : "world-home";
                suffix = "sp";
            } else if (control == 0x011e2d9b) {
                set = "world-mall";
                suffix = "sp";
            }
            bool ready = sub_078dba0(set);
            bool languageReady = sub_078dcf0(suffix);
            target = 1.0f;
            if (ready && languageReady) {
                switch (control) {
                case 0x99efbaa0:
                case 0xed9d8ae1: label = 0x04e5681e; break;
                case 0xe789553e: label = 0x06910134; break;
                case 0x011e2d9b: label = 0x838d2ae7; break;
                default: RECON_ASSERT(false, "false", MENU_DATA_FILE, "UpdateFade", 0x111);
                }
                break;
            }
            float progress, eta;
            GetProgressForMenu(ready ? nullptr : set, suffix, &progress, &eta);
            buf[0] = 0;
            char tmp[0x100];
            if (progress != 0.0f) {
                if (ready) {
                    uint32_t lang = g_1a89630.m_current[2];
                    const char* name = text(g_1a89630.m_languages[lang].m_nameId);
                    sub_0be51e0(&g_1a89460, tmp, 0x100, 0x7d792f26, name, nullptr, nullptr);
                    strlcat(buf, tmp, 0x400);
                    strlcat(buf, "\n", 0x400);
                }
                sub_0bea7c0(tmp, 0x100, progress * 100.0f, 2);
                // The original uses the formatted number itself as the format string.
                const char* number = sub_031e190(tmp);
                sub_0be51e0(&g_1a89460, tmp, 0x100, 0x3031e792, number, nullptr, nullptr);
                strlcat(buf, tmp, 0x400);
            } else {
                strlcat(buf, text(0xd11df24f), 0x400);
            }
            strlcat(buf, "\n", 0x400);
            sub_0be5750(&g_1a89460, tmp, 0x100, 0xc9e001a3, uint32_t(int64_t(eta)));
            strlcat(buf, tmp, 0x400);
            strlcat(buf, "\n", 0x400);
            int state = 0;
            if (sceNetCtlGetState(&state) < 0 || state != 3) {
                strlcat(buf, text(0x88a082af), 0x400);
                strlcat(buf, "\n", 0x400);
            }
            label = 0;
            break;
        }
        }
        if (replacement && id == 0x74898bf1) {
            label = replacement;
            target = 1.0f;
        }
    }
    *fade = approach(*fade, target, dt * 1.5f);
}

// Slot +0x058
// @func 0x0031ef10
const char* sub_031ef10(Unk_MenuDataSource* p, int index, int column)
{
    return sub_0be50f0(&g_1a89460, at<uint32_t>(p, 0x20 + ptrdiff_t(index) * 4));
}

// Slot +0x000
// @func 0x0031ef30
int sub_031ef30(Unk_MenuDataSource* p)
{
    float value = *at<float*>(p, 0x10);
    float middle = at<float>(p, 0x20);
    float result;
    if (middle > value) {
        float low = at<float>(p, 0x1c);
        float t = unit((value - low) / (middle - low));
        result = (1.0f - t) * 0.0f + t * 0.5f;
    } else {
        float t = unit((value - middle) / (at<float>(p, 0x24) - middle));
        result = (1.0f - t) * 0.5f + t;
    }
    return int(result * at<int>(p, 0x18) + 0.5f);
}

// Slot +0x008
// The step count and the low bound are read together as one 8-byte value [V 0x31efd0].
struct Unk_031efd0_Range
{
    int32_t m_steps;   // +0x18
    float   m_low;     // +0x1c
};

static inline Unk_031efd0_Range stepRange(Unk_MenuDataSource* p)
{
    return at<Unk_031efd0_Range>(p, 0x18);
}

// @func 0x0031efd0
void sub_031efd0(Unk_MenuDataSource* p, int value)
{
    const Unk_031efd0_Range range = stepRange(p);
    float t = float(value) / range.m_steps;
    float middle = at<float>(p, 0x20);
    float* out = at<float*>(p, 0x10);
    if (t < 0.5f) {
        t = unit(t + t);
        *out = range.m_low * (1.0f - t) + middle * t;
    } else {
        t -= 0.5f;
        t = unit(t + t);
        *out = middle * (1.0f - t) + at<float>(p, 0x24) * t;
    }
}

// Slot +0x040
// @func 0x0031f070
const char* sub_031f070(Unk_MenuDataSource* p)
{
    if (at<uint32_t>(p, 8) == 0x88df46b9 && !sub_0aebba0(g_181a770))
        return "";
    return sub_031e350(p);
}

// Slot +0x040
// @func 0x0031f0e0
const char* sub_031f0e0(Unk_MenuDataSource* p)
{
    uint32_t id = at<uint32_t>(p, 8);
    if (!id)
        return "";
    if (id == 0xbdb14168)
        return " ";
    return sub_0be50f0(&g_1a89460, id);
}

// Slot +0x058
// @func 0x0031f110
const char* sub_031f110(Unk_MenuDataSource* p, int index, int column)
{
    if (column)
        return "";
    uint32_t category = at<uint32_t>(p, 0x18);
    uint32_t lang = g_1a89630.m_lists[category].m_indices[index];
    return sub_0be50f0(&g_1a89460, g_1a89630.m_languages[lang].m_nameId);
}

// Slot +0x050
// @func 0x0031f150
int sub_031f150(Unk_MenuDataSource* p)
{
    uint32_t category = at<uint32_t>(p, 0x18);
    return category == 4 ? 99 : g_1a89630.m_lists[category].m_count - 1;
}

// INFERRED: flag at +0x10 with the index at +0x14; 0x31f180 copies the pair as one 8-byte
// value (mov rax, [rdi+0x10]; test al; shr rax, 32).  File-local: only this TU reads it.
struct Unk_MenuIndexOverride
{
    U8   m_set;     // +0x00
    int  m_index;   // +0x04
};

// Q14: the pair returned by value (in rax) gives the original's single 8-byte read.
static inline Unk_MenuIndexOverride GetIndexOverride(Unk_MenuDataSource* p)
{
    return at<Unk_MenuIndexOverride>(p, 0x10);
}

// Slot +0x000
// @func 0x0031f180
int sub_031f180(Unk_MenuDataSource* p)
{
    const Unk_MenuIndexOverride o = GetIndexOverride(p);
    if (o.m_set)
        return o.m_index;
    uint32_t category = at<uint32_t>(p, 0x18);
    uint32_t lang = g_1a89630.m_current[category];
    int index = g_1a89630.sub_0bea100(category, g_1a89630.m_languages[lang].m_id);
    return index < 0 ? 0 : index;
}

// @func 0x0031f1c0
int sub_031f1c0(Unk_MenuDataSource* p, uint32_t lang)
{
    int index = g_1a89630.sub_0bea100(at<uint32_t>(p, 0x18), lang);
    return index < 0 ? 0 : index;
}

// Slot +0x008
// @func 0x0031f1e0
void sub_031f1e0(Unk_MenuDataSource* p, int index)
{
    if (at<bool>(p, 0x10)) {
        at<int>(p, 0x14) = index;
        return;
    }
    uint32_t category = at<uint32_t>(p, 0x18);
    uint32_t lang = g_1a89630.m_lists[category].m_indices[index];
    g_1a89630.sub_0be9f40(category, g_1a89630.m_languages[lang].m_id);
}

// Slot +0x038
// @func 0x0031f220
void sub_031f220(Unk_MenuDataSource* p)
{
    if (!at<bool>(p, 0x10))
        return;
    uint32_t category = at<uint32_t>(p, 0x18);
    uint32_t lang = g_1a89630.m_current[category];
    int index = g_1a89630.sub_0bea100(category, g_1a89630.m_languages[lang].m_id);
    at<int>(p, 0x14) = index < 0 ? 0 : index;
}

// Slot +0x058
// @func 0x0031f260
const char* sub_031f260(Unk_MenuDataSource* p, int index, int column)
{
    if (!column) {
        switch (index) {
        case 0: return sub_0be50f0(&g_1a89460, 0x83d4317d);
        case 1: return sub_0be50f0(&g_1a89460, 0x95877f80);
        case 2: return sub_0be50f0(&g_1a89460, 0x0c08ab66);
        }
    }
    return "";
}

// Slot +0x048
// @func 0x0031f2b0
int sub_031f2b0(Unk_MenuDataSource* p)
{
    return 0;
}

// Slot +0x050
// @func 0x0031f2c0
int sub_031f2c0(Unk_MenuDataSource* p)
{
    return 1;
}

// Slot +0x000
// @func 0x0031f2d0
int sub_031f2d0(Unk_MenuDataSource* p)
{
    return at<int>(g_181a770, 0x7fc);
}

// Slot +0x008
// @func 0x0031f2e0
void sub_031f2e0(Unk_MenuDataSource* p, int value)
{
    at<int>(g_181a770, 0x7fc) = value;
}

// Slot +0x150
// @func 0x0031f2f0
bool sub_031f2f0(Unk_MenuDataSource* p)
{
    return sub_0b28670();
}

// Slot +0x000
// @func 0x0031f300
int sub_031f300(Unk_MenuDataSource* p)
{
    float level = sub_070d4b0(&g_1622210, at<int>(p, 0x10));
    return int(level * at<int>(p, 0x14) + 0.5f);
}

// Slot +0x008
// @func 0x0031f340
void sub_031f340(Unk_MenuDataSource* p, int value)
{
    float level = float(value) / at<int>(p, 0x14);
    sub_070d480(&g_1622210, at<int>(p, 0x10), level);
    if (at<int>(p, 0x10) == 0) {
        sub_070d480(&g_1622210, 4, level);
        sub_070d480(&g_1622210, 14, level);
    }
    if (at<int>(p, 0x10) == 3)
        sub_070d480(&g_1622210, 5, level);
}

// Slot +0x058
// @func 0x0031f3d0
const char* sub_031f3d0(Unk_MenuDataSource* p, int index, int column)
{
    if (column)
        return "";
    switch (index) {
    case 1: return text(0x66a379ad);
    case 2: return text(0x3b87932c);
    case 3: return text(0x68fee0c4);
    case 4: return text(0xd256f576);
    case 5: return text(0xac417e81);
    }
    uint32_t id = 0x66a379ad;
    if (g_1622210.m_40) {
        switch (g_1622210.m_a4) {
        case 2: id = 0x3b87932c; break;
        case 3: id = 0x68fee0c4; break;
        case 4: id = 0xd256f576; break;
        case 5: id = 0xac417e81; break;
        }
    }
    const char* label = text(0x4dc3b8c0);
    return sub_031e250("%s (%s)", label, text(id));
}

// Slot +0x048
// @func 0x0031f4d0
int sub_031f4d0(Unk_MenuDataSource* p)
{
    return 0;
}

// Slot +0x050
// @func 0x0031f4e0
int sub_031f4e0(Unk_MenuDataSource* p)
{
    return 5;
}

// Slot +0x000
// @func 0x0031f4f0
int sub_031f4f0(Unk_MenuDataSource* p)
{
    if (g_1622210.m_40)
        return g_1622210.m_90;
    return 0;
}

// Slot +0x008
// @func 0x0031f510
void sub_031f510(Unk_MenuDataSource* p, int value)
{
    sub_070b1f0(&g_1622210, value);
    sub_070b2f0(&g_1622210, false);
}

// Slot +0x028
// @func 0x0031f540
void sub_031f540(Unk_MenuDataSource* p)
{
    int& count = at<int>(p, 0x20);
    count = 0;
    for (int i = 0; i < 4; ++i) {
        if (sub_070c2b0(&g_1622210, i))
            at<int>(p, 0x10 + ptrdiff_t(count++) * 4) = i;
    }
}

// Slot +0x058
// @func 0x0031f5f0
const char* sub_031f5f0(Unk_MenuDataSource* p, int index, int column)
{
    if (column)
        return "";
    switch (at<int>(p, 0x10 + ptrdiff_t(index) * 4)) {
    case 1: return text(0xa0e966b7);
    case 2: return text(0x93e7057a);
    case 3: return text(0x33159b75);
    }
    uint32_t id = 0xa0e966b7;
    if (g_1622210.m_40) {
        switch (g_1622210.m_a8) {
        case 3: id = 0x33159b75; break;
        case 2: id = 0x93e7057a; break;
        }
    }
    const char* label = text(0x4dc3b8c0);
    return sub_031e250("%s (%s)", label, text(id));
}

// Slot +0x000
// @func 0x0031f6d0
int sub_031f6d0(Unk_MenuDataSource* p)
{
    int count = at<int>(p, 0x20);
    if (count <= 0)
        return -1;
    int value = 0;
    if (g_1622210.m_40)
        value = g_1622210.m_94;
    for (int i = 0; i < count; ++i)
        if (at<int>(p, 0x10 + ptrdiff_t(i) * 4) == value)
            return i;
    return -1;
}

// Slot +0x008
// @func 0x0031f720
void sub_031f720(Unk_MenuDataSource* p, int value)
{
    sub_070b220(&g_1622210, at<int>(p, 0x10 + ptrdiff_t(value) * 4));
    sub_070b2f0(&g_1622210, false);
}

// Slot +0x058
// @func 0x0031f750
const char* sub_031f750(Unk_MenuDataSource* p, int index, int column)
{
    if (column)
        return "";
    switch (index) {
    case 1: return text(0xb12ab8a6);
    case 2: return text(0xf4f2a72a);
    case 3: return text(0x634eb213);
    }
    uint32_t id = 0xb12ab8a6;
    if (g_1622210.m_40) {
        switch (g_1622210.m_ac) {
        case 3: id = 0x634eb213; break;
        case 2: id = 0xf4f2a72a; break;
        }
    }
    const char* label = text(0x4dc3b8c0);
    return sub_031e250("%s (%s)", label, text(id));
}

// Slot +0x048
// @func 0x0031f830
int sub_031f830(Unk_MenuDataSource* p)
{
    return 0;
}

// Slot +0x050
// @func 0x0031f840
int sub_031f840(Unk_MenuDataSource* p)
{
    return 3;
}

// Slot +0x000
// @func 0x0031f850
int sub_031f850(Unk_MenuDataSource* p)
{
    if (g_1622210.m_40)
        return g_1622210.m_98;
    return 0;
}

// Slot +0x008
// @func 0x0031f870
void sub_031f870(Unk_MenuDataSource* p, int value)
{
    sub_070b290(&g_1622210, value);
    sub_070b2f0(&g_1622210, false);
}

// Slot +0x058
// @func 0x0031f8a0
const char* sub_031f8a0(Unk_MenuDataSource* p, int index, int column)
{
    if (column)
        return "";
    switch (index) {
    case 1: return text(0xccc2ee05);
    case 2: return text(0xbe52b652);
    case 3: return text(0xe82d1118);
    case 4: return text(0x9a0cde45);
    case 5: return text(0xbf732acd);
    }
    uint32_t id = 0x9a0cde45;
    if (g_1622210.m_40) {
        switch (g_1622210.m_b0) {
        case 1: id = 0xccc2ee05; break;
        case 2: id = 0xbe52b652; break;
        case 3: id = 0xe82d1118; break;
        case 4: id = 0x9a0cde45; break;
        case 5: id = 0xbf732acd; break;
        }
    }
    const char* label = text(0x4dc3b8c0);
    return sub_031e250("%s (%s)", label, text(id));
}

// Slot +0x048
// @func 0x0031f9a0
int sub_031f9a0(Unk_MenuDataSource* p)
{
    return 0;
}

// Slot +0x050
// @func 0x0031f9b0
int sub_031f9b0(Unk_MenuDataSource* p)
{
    return 5;
}

// Slot +0x000
// @func 0x0031f9c0
int sub_031f9c0(Unk_MenuDataSource* p)
{
    if (g_1622210.m_40)
        return g_1622210.m_9c;
    return 0;
}

// Slot +0x008
// @func 0x0031f9e0
void sub_031f9e0(Unk_MenuDataSource* p, int value)
{
    sub_070b2b0(&g_1622210, value);
    sub_070b2f0(&g_1622210, false);
}

// Slot +0x028
// @func 0x0031fa10
void sub_031fa10(Unk_MenuDataSource* p)
{
    at<int>(p, 0x1c) = 2;
    at<int>(p, 0x10) = 0;
    at<int>(p, 0x14) = 2;
}

// Slot +0x058
// @func 0x0031fa30
const char* sub_031fa30(Unk_MenuDataSource* p, int index, int column)
{
    if (column)
        return "";
    switch (at<int>(p, 0x10 + ptrdiff_t(index) * 4)) {
    case 1: return text(0xce40bad4);
    case 2: return text(0x0affb6d7);
    }
    uint32_t id = 0xce40bad4;
    if (g_1622210.m_40 && g_1622210.m_b4 == 2)
        id = 0x0affb6d7;
    const char* label = text(0x4dc3b8c0);
    return sub_031e250("%s (%s)", label, text(id));
}

// Slot +0x000
// @func 0x0031faf0
int sub_031faf0(Unk_MenuDataSource* p)
{
    int value = 0;
    if (g_1622210.m_40)
        value = g_1622210.m_a0;
    return value == 0 ? 0 : value == 2 ? 1 : -1;
}

// Slot +0x008
// @func 0x0031fb20
void sub_031fb20(Unk_MenuDataSource* p, int value)
{
    sub_070b2d0(&g_1622210, at<int>(p, 0x10 + ptrdiff_t(value) * 4));
    sub_070b2f0(&g_1622210, false);
}

// Slot +0x040
// @func 0x0031fb50
const char* sub_031fb50(Unk_MenuDataSource* p)
{
    switch (audioMode()) {
    case 0: return text(0x29282608);
    case 1: return text(0x08eb0c14);
    case 2: return text(0x479eba25);
    case 3: return text(0x67db0d73);
    default: return "";
    }
}

// Slot +0x028
// @func 0x0031fbf0
void sub_031fbf0(Unk_MenuDataSource* p)
{
    int value = 1;
    if (g_1622210.m_40)
        value = g_1622210.m_a8;
    at<bool>(p, 0x15) = false;
    switch (at<int>(p, 0x10)) {
    case 1: at<bool>(p, 0x15) = value == 1; break;
    case 2: at<bool>(p, 0x15) = uint32_t(value) - 1 < 2; break;
    }
}

// Slot +0x040
// @func 0x0031fc30
const char* sub_031fc30(Unk_MenuDataSource* p)
{
    if (at<bool>(p, 0x15))
        return "";
    int current = 1;
    if (g_1622210.m_40)
        current = g_1622210.m_a8;
    switch (at<int>(p, 0x10)) {
    case 0: return text(0x809e21e8);
    case 1:
        if (current == 2)
            return text(0x96fd9ba0);
        return current == 3 ? text(0xb80096fc) : "";
    case 2: return current == 3 ? text(0x96fd9ba0) : "";
    default: return "";
    }
}

// Slot +0x058
// @func 0x0031fcb0
const char* sub_031fcb0(Unk_MenuDataSource* p, int index, int column)
{
    if (column || at<bool>(p, 0x15))
        return "";
    return sub_031e250("\xc2\xb1%u\xc2\xb0", uint32_t(index) * 5);
}

// Slot +0x048
// @func 0x0031fce0
int sub_031fce0(Unk_MenuDataSource* p)
{
    int lo = -1, hi = -1;
    sub_070c3e0(&g_1622210, &lo, &hi, at<int>(p, 0x10));
    return lo < 0 ? 3 : lo / 5;
}

// Slot +0x050
// @func 0x0031fd40
int sub_031fd40(Unk_MenuDataSource* p)
{
    int lo = -1, hi = -1;
    sub_070c3e0(&g_1622210, &lo, &hi, at<int>(p, 0x10));
    return hi < 0 ? 33 : hi / 5;
}

// Slot +0x000
// @func 0x0031fda0
int sub_031fda0(Unk_MenuDataSource* p)
{
    int mode = audioMode();
    int angles[3];
    sub_070c080(&g_1622210, &angles[0], &angles[1], &angles[2], mode);
    int value = angles[at<uint32_t>(p, 0x10)];
    return value > 0 ? value / 5 : value;
}

// Slot +0x008
// @func 0x0031fe20
void sub_031fe20(Unk_MenuDataSource* p, int value)
{
    int mode = audioMode();
    int angles[3];
    sub_070c080(&g_1622210, &angles[0], &angles[1], &angles[2], mode);
    uint32_t index = at<uint32_t>(p, 0x10);
    angles[index] = int(uint32_t(value) * 5);
    sub_070be20(&g_1622210, mode, angles[0], angles[1], angles[2], index);
    sub_070b2f0(&g_1622210, false);
}

// Slot +0x0a0
// @func 0x0031fec0
void sub_031fec0(Unk_MenuDataSource* p, bool on)
{
    at<bool>(p, 0x14) = on;
}

// Slot +0x028
// @func 0x0031fed0
void sub_031fed0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x0a0
// @func 0x0031fee0
void sub_031fee0(Unk_MenuDataSource* p, bool on)
{
    at<bool>(p, 0x10) = on;
    if (on)
        sub_03eada0(g_15d38c0, at<int>(sub_03a6f50(g_15c1f80), 0x1e40) == 2);
    else
        sub_03eada0(g_15d38c0, false);
    sub_03e8230(g_15d38c0);
}

// Slot +0x058
// @func 0x0031ff40
const char* sub_031ff40(Unk_MenuDataSource* p, int index, int column)
{
    if (column)
        return "";
    switch (index) {
    case 1: return text(0x79410f0d);
    case 2: return text(0xcb842a4a);
    case 3: return text(0x7bd2477c);
    case 0: return text(0x2a73aa5e);
    default: return text(0x2a73aa5e);
    }
}

// Slot +0x000
// @func 0x0031ffb0
int sub_031ffb0(Unk_MenuDataSource* p)
{
    return at<int>(sub_03a6f50(g_15c1f80), 0x1e40);
}

// Slot +0x008
// @func 0x0031ffd0
void sub_031ffd0(Unk_MenuDataSource* p, int value)
{
    at<int>(sub_03a6f50(g_15c1f80), 0x1e40) = value;
    if (at<bool>(p, 0x10))
        sub_03eada0(g_15d38c0, value == 2);
    sub_03e8230(g_15d38c0);
}

// @func 0x00320020
uint32_t sub_0320020(Unk_MenuDataSource* p, int index)
{
    switch (index) {
    case -4: return 0x20736166;
    case -3: return 0xb4d476df;
    case -2: return 0x52eddd15;
    case -1: return 0xb189f54d;
    default: return 0;
    }
}

// Slot +0x028
// @func 0x00320040
void sub_0320040(Unk_MenuDataSource* p)
{
    int& found = at<int>(p, 0x4c4);
    int& count = at<int>(p, 0x4c8);
    int& total = at<int>(p, 0x4cc);
    found = count = total = 0;
    Unk_SaveStoryId story = sub_0810ac0();
    for (int i = 0; i < 4; ++i) {
        int index = story.m_value;
        uint8_t* manager = g_156abe0;
        RECON_ASSERT(uint32_t(index) < 2, "storyIndex >= 0 && storyIndex < SaveWorker::kStoryCount",
                     ".\\game/treasuremanager.h", "GetNumTotal", 0x103);
        total += manager[0x16538 + ptrdiff_t(index) * 5 + i];
    }
    void* table = (void*)LookupPointer(0x8ad2cfce);
    if (!table)
        return;
    uint32_t n = at<uint32_t>(table, 0);
    for (uint32_t group = 0; group < 4; ++group) {
        bool first = true;
        for (uint32_t i = 0; i < n; ++i) {
            void* row = (void*)(at<uintptr_t>(table, 8) + uintptr_t(i) * 0x60);
            if (!row || at<uint32_t>(row, 0x2c) != group)
                continue;
            if (!g_156942a && !g_156abe0[0x16470 + ptrdiff_t(int(i))])
                continue;
            if ((at<uint8_t>(row, 0x5c) ^ 1) != (story.m_value == g_1647ac0.m_value))
                continue;
            if (first) {
                first = false;
                at<int16_t>(p, 0x14 + ptrdiff_t(count++) * 2) = int16_t(-1 - int(group));
            }
            at<int16_t>(p, 0x14 + ptrdiff_t(count++) * 2) = int16_t(i);
            ++found;
        }
    }
}

// Slot +0x040
// @func 0x00320320
const char* sub_0320320(Unk_MenuDataSource* p)
{
    void* settings = g_156a488;
    Unk_SaveStoryId story = sub_0810ac0();
    if (!*sub_00571a0(settings, story))
        return "";
    sub_0be5380(&g_1a89460, g_1590270, 0x400, 0x7d318ab3, at<int>(p, 0x4c4), at<int>(p, 0x4cc));
    return g_1590270;
}

// Slot +0x008
// @func 0x003203a0
void sub_03203a0(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x050
// @func 0x003203b0
int sub_03203b0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x4c8) - 1;
}

// @func 0x003203c0
int sub_03203c0(Unk_MenuDataSource* p, int index)
{
    return at<int16_t>(p, 0x14 + ptrdiff_t(index) * 2);
}

// Slot +0x058
// INFERRED: 0x60-byte rows of the table LookupPointer(0x8ad2cfce). File-local overlay.
struct Unk_8ad2cfceRow
{
    uint32_t    m_00;
    uint32_t    m_04;   // text id
    uint8_t     m_08[0x10];
    const char* m_18;
    uint8_t     m_20[0x40];
};

// @func 0x003203d0
const char* sub_03203d0(Unk_MenuDataSource* p, int index, int column)
{
    if (!at<int>(p, 0x4c8))
        return "";
    int value = sub_03203c0(p, index);
    void* table = (void*)LookupPointer(0x8ad2cfce);
    if (!table)
        return "";
    if (value >= 0) {
        const Unk_8ad2cfceRow* row = &at<Unk_8ad2cfceRow*>(table, 8)[value];
        if (!row)
            return "";
        // Q14: tests written in reverse; 3.8.1 emits equality chains in reverse source order
        if (column == 0)
            return text(row->m_04);
        if (column == 7)
            return row->m_18;
        return "";
    }
    uint32_t id = sub_0320020(p, value);
    return column ? "" : text(id);
}

// Slot +0x060
// @func 0x00320480
uint32_t sub_0320480(Unk_MenuDataSource* p, int index, int column)
{
    return sub_03203c0(p, index) < 0 && column == 2 ? 0x80404040 : 0xffffffff;
}

// Slot +0x040
// @func 0x003204a0
const char* sub_03204a0(Unk_MenuDataSource* p)
{
    return "";
}

// Slot +0x028
// @func 0x003204b0
void sub_03204b0(Unk_MenuDataSource* p)
{
    int& count = at<int>(p, 0x14);
    count = 0;
    bool special = at<int>(p, 0x158) == 1;
    if (!special) {
        count = 1;
        at<int16_t>(p, 0x18) = -1;
    }
    int n = g_15686f0.sub_00313c0();
    if (n > 0 && n <= 159) {
        bool inserted = false;
        for (int i = 0; i < n; ++i) {
            const Unk_TrophyDef* entry = g_15686f0.sub_00313e0(i);
            using Query = uint8_t (*)(void*);
            uint8_t state = at<Query*>(g_156a488, 0)[4](g_156a488);
            uint32_t flags = entry->m_flags;
            if (special) {
                if (!(flags & 1) || (state & 1))
                    continue;
            } else {
                if (state && (flags & 1))
                    continue;
                if (!inserted && (flags & 1)) {
                    at<int16_t>(p, 0x18 + ptrdiff_t(count++) * 2) = -2;
                    inserted = true;
                }
                if (flags & 0x10)
                    continue;
            }
            at<int16_t>(p, 0x18 + ptrdiff_t(count++) * 2) = int16_t(i);
        }
    }
    if (at<int>(p, 0x10) > count - 1)
        at<int>(p, 0x10) = count - 1;
}

// Slot +0x058
template <class Entry>
static inline bool trophyHidden(const Entry* entry, uint32_t index)
{
    if (!(entry->m_flags & 8))
        return false;
    if (g_15686f0.sub_0031640(index))
        return false;
    if (entry->m_trophyId != -1 && g_15686f0.m_unlocked[entry->m_trophyId])
        return false;
    return true;
}

// @func 0x00320620
const char* sub_0320620(Unk_MenuDataSource* p, int index, int column)
{
    uint32_t i = at<uint16_t>(p, 0x18 + ptrdiff_t(index) * 2);
    if (i == 0xffff)
        return column ? "" : text(0x1a09edb8);
    if (i == 0xfffe)
        return column ? "" : text(0x37d314bb);
    if (i >= uint32_t(g_15686f0.sub_00313c0()))
        return "";
    const auto* entry = g_15686f0.sub_00313e0(i);
    bool hidden = trophyHidden(entry, i);
    if (!column) {
        if (hidden)
            return text(0x87479cc3);
        return text(entry->field_00);
    }
    if (column == 3) {
        if (!hidden)
            return text(entry->pad_14); // [V] +0x14 is a text id despite provisional padding name.
    }
    return "";
}

// Slot +0x070
// @func 0x00320730
void* sub_0320730(void* out, Unk_MenuDataSource* p, int index, uint32_t key)
{
    uint32_t i = at<uint16_t>(p, 0x18 + ptrdiff_t(index) * 2);
    if (i == 0xfffe || i == 0xffff)
        return menuImage(out, nullptr);
    if (i < uint32_t(g_15686f0.sub_00313c0())) {
        const auto* entry = g_15686f0.sub_00313e0(i);
        if (key == 0xf5a294f3) {
            int id = entry->m_trophyId;
            if (id < 0)
                return hudImage(out, 0x0d289975);
            if (g_15686f0.m_unlocked[id])
                return hudImage(out, 0xa07ffbfe);
            return hudImage(out, 0xab6b6a43);
        }
        if (!key && !(entry->m_flags & 1) && g_15686f0.sub_0031640(i))
            return hudImage(out, 0xfa86b748);
    }
    return menuImage(out, nullptr);
}

// Slot +0x060
// @func 0x00320840
uint32_t sub_0320840(Unk_MenuDataSource* p, int index, int column)
{
    if (at<uint16_t>(p, 0x18 + ptrdiff_t(index) * 2) >= 0xfffe)
        return column == 2 ? 0x80404040 : 0xffffffff;
    if (column != 2)
        g_15686f0.sub_00313c0();
    return 0xffffffff;
}

// Slot +0x050
// @func 0x00320890
int sub_0320890(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x14) - 1;
}

// INFERRED: 0x20-byte rows of the statistics table (LookupPointer 0x1b46fb74; count at +0, rows at +8).
// File-local overlay: only this TU reads the rows.
struct Unk_1b46fb74Row
{
    uint32_t m_00;   // statistic id
    uint32_t m_04;   // text id; 0 hides the row
    uint32_t m_08;   // flags (0x200 time, 0x400 header, 0x800, 0x1000)
    uint8_t  m_0c[0x14];
};
struct Unk_1b46fb74
{
    uint32_t          m_00;   // row count
    uint32_t          m_04;
    Unk_1b46fb74Row*  m_08;
};

// @func 0x003208a0
uint32_t sub_03208a0(void)
{
    void* table = (void*)LookupPointer(0x1b46fb74);
    uint32_t count = 0;
    if (table) {
        for (uint64_t i = 0; i < at<uint32_t>(table, 0); ++i)
            count += at<Unk_1b46fb74Row*>(table, 8)[i].m_04 != 0;
    }
    return count;
}

// @func 0x00320b90
void* sub_0320b90(uint32_t index)
{
    const Unk_1b46fb74* table = (const Unk_1b46fb74*)LookupPointer(0x1b46fb74);
    if (table) {
        for (uint32_t i = 0; i < table->m_00; ++i) {
            if (table->m_08[i].m_04)
                --index;
            if (index == 0xffffffff)
                return &table->m_08[i];
        }
    }
    return nullptr;
}

// Slot +0x058
// @func 0x00320bf0
const char* sub_0320bf0(Unk_MenuDataSource* p, int index, int column)
{
    void* row = sub_0320b90(index);
    if (!row)
        return "";
    if (!column) {
        const char* label = sub_0be4d80(&g_1a89460, at<uint32_t>(row, 4));
        return sub_031e190((at<uint32_t>(row, 8) & 0x400) ? "%s" : "  %s", label);
    }
    if (column != 1 || (at<uint32_t>(row, 8) & 0x400))
        return "";
    int value = 0;
    if (!sub_04f4990(g_15eed78, &value, at<uint32_t>(row, 0)))
        return "";
    if (at<uint32_t>(row, 0) == 0xc15fff75)
        value = at<int>(g_156a488, 0x3518);
    uint32_t flags = at<uint32_t>(row, 8);
    if (flags & 0x200) {
        uint32_t seconds = value / 1000;
        if (seconds >= 3600)
            return sub_031e190("%d:%02d:%02d", int(seconds / 3600), int(seconds / 60 % 60), int(seconds % 60));
        return sub_031e190("%d:%02d", int(seconds / 60), int(seconds % 60));
    }
    if (flags & 0x800) {
        char buf[64];
        sub_0bea7c0(buf, 64, float(value), 0);
        return sub_031e190(buf);
    }
    if (flags & 0x1000)
        return sub_031e190("%.03f", float(value) / 1000.0f / 1000.0f);
    return sub_031e190("%i", value);
}

// Slot +0x060
// @func 0x00320e20
uint32_t sub_0320e20(Unk_MenuDataSource* p, int index, int column)
{
    void* table = (void*)LookupPointer(0x1b46fb74);
    Unk_1b46fb74Row* rows = at<Unk_1b46fb74Row*>(table, 8);
    uint32_t remaining = index;
    // Original assumes the index is valid and does not check the row count.
    for (uint32_t i = 0; ; ++i) {
        Unk_1b46fb74Row* row = &rows[i];
        remaining -= row->m_04 != 0;
        if (remaining == 0xffffffff)
            return (row->m_08 & 0x400) ? (column == 2 ? 0x80404040 : 0xffffffff) : 0xffffffff;
    }
}

// Slot +0x050
// @func 0x00320e80
int sub_0320e80(Unk_MenuDataSource* p)
{
    return int(sub_03208a0() - 1);
}

// @func 0x00321160
void sub_0321160(void* p, uint32_t id, int value)
{
    at<uint32_t>(p, 8) = id;
    at<uint32_t>(p, 0xc) = 0;
    at<void**>(p, 0) = vt_14a81d8 + 2;
    at<int>(p, 0x10) = value;
}

// Slot +0x040
// @func 0x00321180
const char* sub_0321180(Unk_MenuDataSource* p)
{
    if (at<uint8_t>(p, 0x10) & 0x10) {
        Unk_SaveStoryId story = sub_0810ac0();
        if (!g_saveMgr.sub_080b1e0(1u << (story.m_value & 31)))
            return "";
    }
    return sub_031e350(p);
}

// Slot +0x058
// @func 0x003211f0
const char* sub_03211f0(Unk_MenuDataSource* p, int index, int column)
{
    if (column)
        return "";
    if ((at<uint32_t>(p, 0x10) & 1) && g_saveMgr.sub_080ad00())
        return text(0xd705c534);
    uint32_t flags = at<uint32_t>(p, 0x10);
    if (flags & 4) {
        sub_0be54e0(&g_1a89460, g_1590270, 0x400, 0xc0871041, int(sub_0837b50()), false);
    } else {
        if (!(flags & 2) || g_saveMgr.m_autoSaveDataId == -1 || g_saveMgr.IsBusy())
            return "";
        if (!g_saveMgr.field_190)
            return "";
        int ticks = int(uint32_t(g_156a480->field_a0) - uint32_t(g_saveMgr.field_190));
        sub_0be54e0(&g_1a89460, g_1590270, 0x400, 0x0e61948a, int(float(ticks) / 300.0f), false);
    }
    return g_1590270;
}

// Slot +0x150
// @func 0x003212f0
bool sub_03212f0(Unk_MenuDataSource* p)
{
    if ((at<uint8_t>(p, 0x10) & 8) && g_saveMgr.IsBusy())
        return false;
    return true;
}

// @func 0x00321320
void sub_0321320(void* p, uint32_t id)
{
    at<uint32_t>(p, 8) = id;
    at<uint32_t>(p, 0xc) = 0;
    at<void**>(p, 0) = vt_14a8390 + 2;
    at<int>(p, 0x10) = 0;
    memset((char*)p + 0x618, 0, 16);
}

// INFERRED: adjacent area records store title, subtitle and first chapter, then
// four collection targets. 0x321716, 0x321c71 and 0x321790 establish the offsets.
struct Unk_0321350Area
{
    uint32_t m_00, m_04;
    int m_08, m_0c[4];
};

struct Unk_0321350
{
    int m_00;
    uint32_t pad_04;
    Unk_0321350Area* m_08;
};

static inline const Unk_0321350* currentAreas()
{
    uint32_t id = sub_0810ac0().m_value == g_1647ac4.m_value ? 0x69f74b66 : 0x00dd979e;
    return (const Unk_0321350*)LookupPointerOrDefault(id, nullptr);
}

// INFERRED: the save and chapter TUs use different names for this same 4-byte id.
static inline void collectCurrentStory(Unk_ChapterCollector& chapters)
{
    const Unk_SaveStoryId story = sub_0810ac0();
    chapters.sub_0648b50(reinterpret_cast<const Unk_StoryId&>(story));
}

// Shared chapter scan at 0x32140d and 0x321c81. The detail menu tracks
// an inclusive range. The summary counts the distinct area boundaries.
static inline void collectChapters(Unk_MenuDataSource* p, const Unk_0321350* areas, bool detail)
{
    Unk_ChapterCollector chapters;
    collectCurrentStory(chapters);
    int last = -1;
    for (uint32_t i = 0; i < chapters.m_count; ++i)
        if (chapters.m_groups[i].m_hasData)
            last = int(i);
    int current = -1;
    for (int i = 0; uint32_t(i) < chapters.m_count; ++i) {
        const auto& group = chapters.m_groups[i];
        if (!group.m_pFirst || (i > last && !group.m_unlocked && !g_1569429 && !g_156942a))
            break;
        for (int j = 0; j < areas->m_00; ++j) {
            if (areas->m_08[j].m_08 != i)
                continue;
            current = j;
            if (!detail)
                ++at<int>(p, 0x61c);
            else if (at<int>(p, 0x8e4) == j)
                at<int>(p, 0x8e8) = i;
            break;
        }
        if (detail && at<int>(p, 0x8e4) == current)
            at<int>(p, 0x8ec) = i;
        int& count = at<int>(p, detail ? 0x8d8 : 0x618);
        ptrdiff_t offset = ptrdiff_t(count) * 0x18;
        at<Unk_TaskNode*>(p, offset + 0x18) = group.m_pFirst;
        at<int>(p, offset + 0x20) = 0;
        at<int>(p, offset + 0x24) = 0;
        at<int>(p, offset + 0x28) = group.m_minChapter;
        ++count;
    }
}

// Slot +0x028
// @func 0x00321350
void sub_0321350(Unk_MenuDataSource* p)
{
    at<int>(p, 0x618) = 0;
    at<int>(p, 0x61c) = 0;
    float dt = at<float>(g_156a480, 0x138);
    at<float>(p, 0x620) = approach(at<float>(p, 0x620), at<float>(p, 0x624), dt + dt);
    const auto* areas = currentAreas();
    if (!areas)
        return;
    collectChapters(p, areas, false);
    for (uint32_t i = 0; i < sub_00691f0(g_156abe0); ++i) {
        void* item = sub_0069210(g_156abe0, i);
        int flag = at<uint8_t>(item, 0x5c) ^ 1;
        if (flag != (sub_0810ac0().m_value == g_1647ac0.m_value))
            continue;
        int chapter = at<int>(item, 0x28);
        if (chapter < 0 || chapter >= at<int>(p, 0x618))
            continue;
        ++at<int>(p, 0x24 + ptrdiff_t(chapter) * 0x18);
        if (sub_0069250(g_156abe0, at<uint32_t>(item, 0)))
            ++at<int>(p, 0x20 + ptrdiff_t(at<int>(item, 0x28)) * 0x18);
    }
    // The clamp really uses the count, not the last valid index.
    if (at<int>(p, 0x10) > at<int>(p, 0x61c))
        at<int>(p, 0x10) = at<int>(p, 0x61c);
}

// Slot +0x058
// @func 0x00321640
const char* sub_0321640(Unk_MenuDataSource* p, int index, int column)
{
    if (!at<int>(p, 0x618) || index >= at<int>(p, 0x61c))
        return "";
    const auto* areas = currentAreas();
    RECON_ASSERT(areas, "pAreas", MENU_DATA_FILE, "GetValueText", 0x765);
    Unk_SaveStoryId story = sub_0810ac0();
    if (!column)
        return text(areas->m_08[index].m_00);
    if (column != 3)
        return "";
    void* treasures = (void*)LookupPointer(0x8ad2cfce);
    RECON_ASSERT(treasures, "pTreasures", MENU_DATA_FILE, "GetValueText", 0x771);
    int totals[4] = {};
    int first = areas->m_08[index].m_08;
    int last = index + 1 < areas->m_00 ? areas->m_08[index + 1].m_08 - 1 : 1000;
    for (int i = 0; i < at<int>(treasures, 0); ++i) {
        int chapter = g_156abe0[0x16470 + ptrdiff_t(i)];
        if (!chapter)
            continue;
        char* row = at<char*>(treasures, 8) + ptrdiff_t(i) * 0x60;
        if ((at<uint8_t>(row, 0x5c) ^ 1) != (story.m_value == g_1647ac0.m_value))
            continue;
        int kind = at<int>(row, 0x2c);
        // Original only checks the upper limit on kind.
        if (chapter > first && chapter - 1 <= last && kind <= 3)
            ++totals[kind];
    }
    char buf[256] = {};
    Unk_SaveStoryId copy(story);
    if (*sub_00571a0(g_156a488, copy)) {
        const uint32_t ids[] = {0x8d493c22, 0x314e0b1d, 0xc354ac1f, 0x0184f892};
        for (int i = 0; i < 4; ++i) {
            if (areas->m_08[index].m_0c[i] > 0) {
                char line[256];
                const char* label = text(ids[i]);
                // Both unbounded calls are present in the image.
                sprintf(line, "%s: %d/%d\n", label, totals[i], areas->m_08[index].m_0c[i]);
                strcat(buf, line);
            }
        }
        if (sub_0810ac0().m_value == g_1647ac4.m_value) {
            char line[128];
            line[0] = 0;
            int value = at<int>(p, 0x28 + ptrdiff_t(first) * 0x18);
            if (value >= 0)
                sub_0be51e0(&g_1a89460, line, 128, 0x75b6c756, sub_03fda80(value), nullptr, nullptr);
            strcat(buf, line);
        }
    }
    return sub_031e190(buf);
}

// Slot +0x060
// @func 0x00321ad0
uint32_t sub_0321ad0(Unk_MenuDataSource* p, int index, int column)
{
    return 0xffffffff;
}

// Slot +0x070
// @func 0x00321ae0
void* sub_0321ae0(void* out, Unk_MenuDataSource* p, int index, uint32_t key)
{
    if (key == 0x2138a9b2) {
        uint32_t id = sub_0810ac0().m_value == g_1647ac4.m_value ? 0x69f74b66 : 0x00dd979e;
        if (LookupPointerOrDefault(id, nullptr)) {
            at<uint32_t>(out, 0) = uint32_t(index) + 0x57;
            at<void*>(out, 8) = nullptr;
            at<uint32_t>(out, 0x10) = 0;
            at<uint32_t>(out, 0x14) = 0;
            at<uint32_t>(out, 0x18) = 0;
            at<uint32_t>(out, 0x1c) = 0xffffffff;
            at<float>(out, 0x20) = 0.0f;
            at<uint32_t>(out, 0x24) = 0xffffffff;
            at<float>(out, 0x28) = 1.25f;
            return out;
        }
    }
    return menuImage(out, nullptr);
}

// Slot +0x048
// @func 0x00321ba0
int sub_0321ba0(Unk_MenuDataSource* p)
{
    return 0;
}

// Slot +0x050
// @func 0x00321bb0
int sub_0321bb0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x61c) - 1;
}

// @func 0x00321bc0
void sub_0321bc0(void* p, uint32_t id)
{
    at<uint32_t>(p, 8) = id;
    at<uint32_t>(p, 0xc) = 0;
    at<void**>(p, 0) = vt_14a8548 + 2;
    at<int>(p, 0x10) = 0;
    at<int>(p, 0x8d8) = 0;
    at<int>(p, 0x8e0) = -1;
}

// Slot +0x028
// @func 0x00321c00
void sub_0321c00(Unk_MenuDataSource* p)
{
    at<int>(p, 0x8d8) = 0;
    const auto* areas = currentAreas();
    if (areas) {
        at<uint32_t>(p, 8) = areas->m_08[at<int>(p, 0x8e4)].m_04;
        collectChapters(p, areas, true);
    }
}

// Slot +0x058
// @func 0x00321e10
const char* sub_0321e10(Unk_MenuDataSource* p, int index, int column)
{
    char buf[128];
    const char* result = "";
    if (at<int>(p, 0x8d8)) {
        const ptrdiff_t i = at<int>(p, 0x8e8) + ptrdiff_t(index);
        // Q14: tests written in reverse; 3.8.1 emits equality chains in reverse source order
        if (column == 0) {
            if (void* node = at<void*>(p, 0x18 + i * 0x18)) {
                buf[0] = 0;
                const char* label = sub_0be4d80(&g_1a89460, at<uint32_t>(node, 0x10));
                if (!label) {
                    sub_0321f20(buf, "%s-%s", *at<const char**>(node, 0xe8), at<const char*>(node, 0));
                    label = buf;
                }
                result = sub_031e190("%s", label);
            }
        } else if (column == 3) {
            buf[0] = 0;
            int value = at<int>(p, 0x28 + ptrdiff_t(int(i)) * 0x18);
            if (value >= 0)
                sub_0be51e0(&g_1a89460, buf, 128, 0x75b6c756, sub_03fda80(value), nullptr, nullptr);
            result = sub_031e190("%s", buf);
        }
    }
    return result;
}

// @func 0x00321f20
char* sub_0321f20(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 128, fmt, args);
    va_end(args);
    return buf;
}

// Slot +0x060
// @func 0x00321fd0
uint32_t sub_0321fd0(Unk_MenuDataSource* p, int index, int column)
{
    return 0xffffffff;
}

// Slot +0x070
// @func 0x00321fe0
void* sub_0321fe0(void* out, Unk_MenuDataSource* p, int index, uint32_t key)
{
    uint32_t id;
    float scale;
    if (key == 0x2138a9b2) {
        id = uint32_t(index) + at<uint32_t>(p, 0x8e8) + 0x38;
        scale = 1.25f;
    } else {
        id = 0;
        scale = 1.0f;
    }
    at<uint32_t>(out, 0) = id;
    // Bytes 4..7 are untouched in the original.
    memset((char*)out + 8, 0, 0x14);
    at<uint32_t>(out, 0x1c) = 0xffffffff;
    at<float>(out, 0x20) = 0.0f; // INFERRED: float, as in the other +0x070 slots
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = scale;
    return out;
}

// Slot +0x048
// @func 0x00322040
int sub_0322040(Unk_MenuDataSource* p)
{
    return 0;
}

// Slot +0x050
// @func 0x00322050
int sub_0322050(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x8ec) - at<int>(p, 0x8e8);
}

// @func 0x00322060
void sub_0322060(void* p)
{
    at<uint32_t>(p, 8) = 0;
    at<uint32_t>(p, 0xc) = 0;
    at<void**>(p, 0) = vt_14a8700 + 2;
    at<uint64_t>(p, 0x10) = 0;
}

// Slot +0x028
// @func 0x00322090
void sub_0322090(Unk_MenuDataSource* p)
{
    float dt = at<float>(g_156a480, 0x138);
    at<float>(p, 0x14) = approach(at<float>(p, 0x14), at<float>(p, 0x18), dt + dt);
}

// Slot +0x070
// @func 0x003220e0
void* sub_03220e0(void* out, Unk_MenuDataSource* p)
{
    at<uint32_t>(out, 0) = at<uint32_t>(p, 0x10) + 0x57;
    // Bytes 4..7 are untouched in the original.
    memset((char*)out + 8, 0, 0x14);
    at<uint32_t>(out, 0x1c) = 0xffffffff;
    // INFERRED: float. The original keeps this zero a separate dword store; an integer zero would be
    // merged with the -1 at +0x1c.
    at<float>(out, 0x20) = 0.0f;
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = 1.25f;
    return out;
}

// Slot +0x028
// @func 0x00322120
void sub_0322120(Unk_MenuDataSource* p)
{
    Unk_SaveStoryId story = sub_0810ac0();
    Unk_ChapterCollector chapters;
    chapters.sub_0648b50(reinterpret_cast<const Unk_StoryId&>(story));
    at<bool>(p, 0x18) = story.m_value == g_1647ac0.m_value && chapters.m_stopChapter >= 0;
}

// Slot +0x040
// @func 0x00322180
const char* sub_0322180(Unk_MenuDataSource* p)
{
    return at<bool>(p, 0x18) ? "" : sub_0be50f0(&g_1a89460, 0x9d39d946);
}

// Slot +0x058
// @func 0x003221a0
const char* sub_03221a0(Unk_MenuDataSource* p, int index, int column)
{
    if (column || at<bool>(p, 0x18))
        return "";
    Unk_SaveStoryId story = sub_0810ac0();
    Unk_TaskNode* node = sub_03222b0(reinterpret_cast<const Unk_StoryId&>(story));
    if (!node)
        return "";
    Unk_TaskNode* child = sub_08361d0(node, true);
    if (child)
        node = child;
    const char* label = sub_0be4d80(&g_1a89460, at<uint32_t>(node, 0x10));
    if (!label)
        label = sub_031e190("%s-%s", *at<const char**>(node, 0xe8), at<const char*>(node, 0));
    RECON_ASSERT(strlen(label) < 256, "strlen(text) < 256", MENU_DATA_FILE, "GetValueText", 0x8c3);
    return label;
}

// @func 0x003222b0
Unk_TaskNode* sub_03222b0(const Unk_StoryId& story)
{
    void* node = GetRestoreTaskSubnode(g_saveMgr.sub_080b890());
    if (node)
        return (Unk_TaskNode*)node;
    return sub_0646f50(story);
}

// @func 0x003222f0
void sub_03222f0(void* p, uint32_t id, int value)
{
    at<uint32_t>(p, 8) = id;
    at<uint32_t>(p, 0xc) = 0;
    at<void**>(p, 0) = vt_14a88b8 + 2;
    at<int>(p, 0x14) = value;
    at<int>(p, 0x10) = 0;
    at<int>(p, 0x18) = 0;
}

// INFERRED: each menu entry occupies 24 bytes. Copy before the availability query.
struct Unk_0322320
{
    uint32_t m_00, m_04;
    const char* m_08;
    uint32_t m_10;
    float m_14;
};

static inline bool readEntry(uint32_t id, uint32_t ordinal, Unk_0322320& entry)
{
    if (!id)
        return false;
    void* data = (void*)sub_0bc4d50(id, at<uint32_t>(g_1524a70.field_00, 0x2f94), nullptr);
    if (!data)
        return false;
    entry = {at<uint32_t>(data, 0x18), ordinal, at<const char*>(data, 8),
             at<uint32_t>(data, 0x10), at<float>(data, 0x24)};
    return true;
}

// Slot +0x028
// @func 0x00322320
void sub_0322320(Unk_MenuDataSource* p)
{
    int& count = at<int>(p, 0x18);
    count = 0;
    uint32_t story = sub_0810ac0().m_value;
    GameTaskSubnodeCollection nodes;
    sub_0837fb0(&nodes, &story, at<int>(p, 0x14) == 0);
    uint32_t ordinal = 0;
    if (at<int>(p, 0x14) == 1) {
        for (uint32_t i = 0; i < nodes.m_numTaskSubnodes; ++i) {
            auto* node = nodes.m_subnodes[i];
            if (!sub_031e110(node) || node->m_pDef->m_id != 0xe81370fe)
                continue;
            Unk_0322320 entry;
            if (!readEntry(at<uint32_t>(node->m_pInfo, 0xc), ordinal + 0x30, entry))
                continue;
            ++ordinal;
            auto flags = sub_0033f10(g_1518510, at<uint32_t>(node->m_pInfo, 0xc));
            if ((flags.m_00 & 1) || g_156942a || g_1569428)
                at<Unk_0322320>(p, 0x20 + ptrdiff_t(count++) * 0x18) = entry;
        }
        return;
    }
    uint32_t tableId = sub_0810ac0().m_value == g_1647ac4.m_value ? 0x54e80479 : 0xd6ecfddc;
    void* table = (void*)LookupPointerOrDefault(tableId, nullptr);
    if (!table)
        return;
    for (int i = 0; i < at<int>(table, 0); ++i) {
        uint32_t id = at<uint32_t>(at<void*>(table, 8), ptrdiff_t(i) * 0x10 + 8);
        auto* node = sub_08380a0(&nodes, id);
        uint32_t key = id;
        if (id != 0xc1c21723) {
            if (!sub_031e110(node))
                continue;
            key = at<uint32_t>(node->m_pInfo, 0xc);
        }
        Unk_0322320 entry;
        if (!readEntry(key, ordinal, entry))
            continue;
        ++ordinal;
        if ((node && node->field_6a >= 0) || id == 0xc1c21723 || at<int>(g_156a488, 0x34d0) ||
            g_156942a || g_1569428)
            at<Unk_0322320>(p, 0x20 + ptrdiff_t(count++) * 0x18) = entry;
    }
}

// Slot +0x058
// Overlay of the entry array of the data source.
struct Unk_0322750_Source
{
    uint8_t     m_00[0x20];
    Unk_0322320 m_entries[1];   // INFERRED: the real count is not visible here
};

static inline const Unk_0322320* entryAt(const Unk_MenuDataSource* p, int index)
{
    return &reinterpret_cast<const Unk_0322750_Source*>(p)->m_entries[index];
}

// @func 0x00322750
const char* sub_0322750(Unk_MenuDataSource* p, int index, int column)
{
    if (!column) {
        const Unk_0322320* entry = entryAt(p, index);
        const char* label = sub_0be4d80(&g_1a89460, entry->m_00);
        if (!label)
            label = entry->m_08;
        return label;
    }
    if (column == 5)
        return entryAt(p, index)->m_08;
    if (column != 3)
        return "";
    char buf[128];
    sub_0be54e0(&g_1a89460, buf, 128, 0, uint32_t(int64_t(entryAt(p, index)->m_14 + 30.0f)), false);
    return sub_031e190("%s", buf);
}

// Slot +0x070
// @func 0x00322810
void* sub_0322810(void* out, Unk_MenuDataSource* p, int index, uint32_t key)
{
    uint32_t id;
    float scale;
    if (key == 0x2138a9b2) {
        id = at<uint32_t>(p, 0x24 + ptrdiff_t(index) * 0x18) + 0x420;
        scale = 1.25f;
    } else {
        id = 0;
        scale = 1.0f;
    }
    at<uint32_t>(out, 0) = id;
    // Bytes 4..7 are untouched in the original.
    memset((char*)out + 8, 0, 0x14);
    at<uint32_t>(out, 0x1c) = 0xffffffff;
    at<float>(out, 0x20) = 0.0f; // INFERRED: float, as in the other +0x070 slots
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = scale;
    return out;
}

// Slot +0x050
// @func 0x00322870
int sub_0322870(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x18) - 1;
}

// @func 0x00322880
void sub_0322880(void* p, uint32_t id)
{
    at<uint32_t>(p, 8) = id;
    at<uint32_t>(p, 0xc) = 0;
    at<void**>(p, 0) = vt_14a8a70 + 2;
    at<int>(p, 0x10) = 0;
}

// Slot +0x028
// @func 0x003228a0
void sub_03228a0(Unk_MenuDataSource* p)
{
    return;
}

// 0x3228b0 and 0x322ba0 both use a signed category count and 32-byte rows.
static inline void* categoryTable(const char* function, int line)
{
    void* table = (void*)LookupPointer(0x4a3f21bb);
    RECON_ASSERT(at<int>(table, 0) < 64, "kMaxExecutionCatagories > pCatagoryArray->m_num",
                 MENU_DATA_FILE, function, line);
    return table;
}

// Slot +0x088
// @func 0x003228b0
void SetValueData(Unk_MenuDataSource* p, int index, uint32_t type, uint32_t action)
{
    RECON_ASSERT(type == 0xa5798db6, "valueDataType == StringId(0xa5798db6U)",
                 MENU_DATA_FILE, "SetValueData", 0x956);
    void* table = categoryTable("SetValueData", 0x958);
    ptrdiff_t offset = ptrdiff_t(index) * 0x20 + 0x18;
    if (sub_0406250(g_15dd3b0, 0, at<uint32_t>(at<void*>(table, 8), offset), 0)) {
        uint32_t step;
        switch (action) {
        case 0x5a329348: case 0x26919b57: step = 1; break;
        case 0x82e223e7: step = 2; break;
        default:
            RECON_ASSERT(false, "false", MENU_DATA_FILE, "SetValueData", 0x968);
            return;
        }
        sub_030f3a0(1);
        void* state = g_15c1f80;
        ptrdiff_t slot = ptrdiff_t(uint32_t(index) + 0x79c) * 4 + 8;
        int next = int(at<uint32_t>(sub_03a6f50(state), slot) + step) % 3;
        at<int>(sub_03a6f50(state), slot) = next;
        return;
    }
    void* category = sub_0405e90(g_15dd3b0, at<uint32_t>(at<void*>(table, 8), offset), 0);
    if (!category)
        return;
    void* rules = at<void*>(category, 0x18);
    int id = -1;
    for (int i = 0; i < at<int>(rules, 0); ++i) {
        char* row = at<char*>(rules, 8) + ptrdiff_t(i) * 12;
        if (at<int>(row, 0) == 4) {
            id = at<int>(row, 8);
            break;
        }
    }
    void* item = sub_03bbe80(g_15c3398, id);
    if (!item) {
        sub_030f3a0(9);
        return;
    }
    if (int(g_151c030.sub_09a0c60()) > 1 || sub_03c1860())
        return;
    if (sub_03b42a0())
        sub_0309890(g_158d680, 0x10ed00db, 0xc6467f2d, 0, 0, 0, 0);
    else if (!sub_09958b0(&g_1520b80, item, 0))
        sub_030f5f0(g_158d680, 0x310c1d9f, sub_040ee00, nullptr);
}

// Slot +0x058
// INFERRED: 0x20-byte rows of the table behind categoryTable(). File-local overlay.
struct Unk_0322ba0_Row
{
    uint32_t    m_00;
    uint32_t    m_04;   // text id
    uint32_t    m_08;   // text id
    uint32_t    m_0c;
    const char* m_10;
    uint8_t     m_18[8];
};

// @func 0x00322ba0
const char* sub_0322ba0(Unk_MenuDataSource* p, int index, int column)
{
    void* table = categoryTable("GetValueText", 0x99c);
    switch (column) {
    case 0: return text(at<Unk_0322ba0_Row*>(table, 8)[index].m_04);
    case 3: return text(at<Unk_0322ba0_Row*>(table, 8)[index].m_08);
    case 5: return at<Unk_0322ba0_Row*>(table, 8)[index].m_10;
    case 9: {
        ptrdiff_t slot = ptrdiff_t(uint32_t(index) + 0x79c) * 4 + 8;
        switch (at<int>(sub_03a6f50(g_15c1f80), slot)) {
        // Q14: cases written in reverse; 3.8.1 emits small switches in reverse source order
        case 2: return text(0x8555826a);
        case 1: return text(0xc345caa0);
        case 0: return text(0xc158e6a5);
        }
    }
    }
    return "";
}

// Slot +0x070
// @func 0x00322cd0
void* sub_0322cd0(void* out, Unk_MenuDataSource* p)
{
    at<uint32_t>(out, 0) = 0;
    // Bytes 4..7 are untouched in the original.
    memset((char*)out + 8, 0, 0x14);
    at<uint32_t>(out, 0x1c) = 0xffffffff;
    // INFERRED: float. The original keeps this zero a separate dword store; an integer zero would be
    // merged with the -1 at +0x1c.
    at<float>(out, 0x20) = 0.0f;
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = 1.0f;
    return out;
}

// Slot +0x050
// @func 0x00322d10
int GetValueMax(Unk_MenuDataSource* p)
{
    const int* count = (const int*)LookupPointer(0x4a3f21bb);
    RECON_ASSERT(*count < 64, "kMaxExecutionCatagories > pCatagoryArray->m_num", MENU_DATA_FILE, "GetValueMax", 0x9c1);
    return *count - 1;
}

// @func 0x00322d70
void sub_0322d70(void* p, uint32_t id)
{
    at<uint32_t>(p, 8) = id;
    at<uint32_t>(p, 0xc) = 0;
    at<void**>(p, 0) = vt_14a8c28 + 2;
    at<int>(p, 0x10) = 0;
}

// Slot +0x028
// @func 0x00322d90
void sub_0322d90(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x058
// @func 0x00322da0
const char* sub_0322da0(Unk_MenuDataSource* p, int index, int column)
{
    switch (column) {
    case 0: {
        // The original returns this pointer even though the allocator scope ends here.
        ScopedTempAllocator scope("", 0, "");
        char* buf = new char[0x1000];
        const char* value = nullptr;
        uint32_t id = 0;
        switch (index) {
        case 0:
            value = &at<char>(&g_1520b80, 0x3810);
            id = 0x57b1e0c3;
            break;
        case 1:
            if (!sub_006ef60(g_156aed8, 5))
                sub_006ef60(g_156aed8, 6);
            value = &at<char>(&g_1520b80, 0x3010);
            id = 0x0da1b3f7;
            break;
        }
        sub_0be51e0(&g_1a89460, buf, 0x1000, id, value, nullptr, nullptr);
        return buf;
    }
    case 3:
        switch (index) {
        case 0: return sub_0be4d80(&g_1a89460, 0xf198cf70);
        case 1: return sub_0be4d80(&g_1a89460, 0x4c79b738);
        }
        break;
    case 5:
        switch (index) {
        case 0: return sub_0be4d80(&g_1a89460, 0x57b1e0c3);
        case 1: return sub_0be4d80(&g_1a89460, 0x0da1b3f7);
        }
        break;
    }
    return "";
}

// Slot +0x070
// @func 0x00322f00
void* sub_0322f00(void* out, Unk_MenuDataSource* p, int index, uint32_t key)
{
    uint32_t id;
    float scale;
    if (key == 0x2138a9b2) {
        uint32_t value = at<uint32_t>(p, 0x10);
        id = value ? value + 0x426 : 0x425;
        scale = 1.25f;
    } else {
        id = 0;
        scale = 1.0f;
    }
    at<uint32_t>(out, 0) = id;
    // Bytes 4..7 are untouched in the original.
    memset((char*)out + 8, 0, 0x14);
    at<uint32_t>(out, 0x1c) = 0xffffffff;
    at<float>(out, 0x20) = 0.0f; // INFERRED: float, as in the other +0x070 slots
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = scale;
    return out;
}

// Slot +0x050
// @func 0x00322f60
int sub_0322f60(Unk_MenuDataSource* p)
{
    return 1;
}

// Slot +0x028
// @func 0x00322f70
void sub_0322f70(Unk_MenuDataSource* p)
{
    void* table = (void*)LookupPointer(0x09804366);
    int& count = at<int>(p, 0x314);
    count = at<int>(table, 0);
    if (count > 0) {
        uint32_t* rows = at<uint32_t*>(table, 8);
        for (int i = 0; i < count; ++i)
            for (int j = 0; j < 4; ++j)
                at<uint32_t>(p, 0x14 + ptrdiff_t(i) * 16 + j * 4) = rows[ptrdiff_t(i) * 4 + j];
    }
}

static inline EntitySpawner* menuSpawner(void* p, int index)
{
    return sub_07a0730(g_1524a70.field_48, at<uint32_t>(p, 0x1c + ptrdiff_t(index) * 16));
}

static inline void menuPreview(void* p, Process* process)
{
    Unk_SsAnimateParams params;
    params.m_animId = at<uint32_t>(p, 0x20 + ptrdiff_t(at<int>(p, 0x10)) * 16);
    params.m_flags &= ~0x18u;
    auto* handle = process ? process->m_pHandle : nullptr;
    uint32_t pid = process ? process->field_8c : 0;
    Unk_BoxedValue result, data, a, b, c;
    data.m_type = 15;
    sub_0becb40((void**)&data.m_value, &params);
    a.m_type = b.m_type = c.m_type = 0;
    a.m_value = b.m_value = c.m_value = 0;
    sub_0a71ca0(&result, handle, pid, 0x09a3f435, handle, pid, &data, &a, &b, &c);
}

// Slot +0x0a0
// @func 0x00322fe0
void sub_0322fe0(Unk_MenuDataSource* p, bool on)
{
    if (!on)
        return;
    auto* source = sub_07a0730(g_1524a70.field_48, 0x1852973e);
    auto* target = menuSpawner(p, at<int>(p, 0x10));
    if (source && target) {
        Locator loc = sub_0795d20(source);
        menuPreview(p, sub_0796530(target, nullptr, &loc, 0, 0, 0xffffffff));
    }
}

// Slot +0x090
// @func 0x00323160
void OnValueChanged(Unk_MenuDataSource* p, int nextIndex, int previousIndex)
{
    auto* source = sub_07a0730(g_1524a70.field_48, 0x1852973e);
    auto* previous = menuSpawner(p, previousIndex);
    auto* next = menuSpawner(p, nextIndex);
    Process* old = previous->GetProcess();
    RECON_ASSERT(old, "pPreProc", MENU_DATA_FILE, "OnValueChanged", 0xa48);
    sub_0a7f5b0(old);
    Locator loc = sub_0795d20(source);
    Process* process = sub_0796530(next, nullptr, &loc, 0, 0, 0xffffffff);
    if (at<uint32_t>(p, 0x20 + ptrdiff_t(at<int>(p, 0x10)) * 16))
        menuPreview(p, process);
}

// Slot +0x058
// @func 0x003233a0
const char* sub_03233a0(Unk_MenuDataSource* p, int index, int column)
{
    return column ? "" : sub_0be50f0(&g_1a89460, *reinterpret_cast<const uint32_t*>(reinterpret_cast<const char*>(p) + 0x18 + ptrdiff_t(index) * 16));
}

// Slot +0x050
// @func 0x003233d0
int sub_03233d0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x314) - 1;
}

// @func 0x003233e0
void sub_03233e0(void* p, int index)
{
    at<uint32_t>(p, 8) = 0;
    at<uint32_t>(p, 0xc) = 0;
    at<void**>(p, 0) = vt_14a8de0 + 2;
    at<int>(p, 0x218) = index;
    at<uint64_t>(p, 0x210) = 0;
}

// INFERRED: 0x20-byte rows of the table LookupPointer(0x8833f04) (count at +0, rows at +8), read by
// 0x323410..0x3235b0. File-local overlay: only this TU reads the rows.
struct Unk_8833f04Row
{
    uint32_t m_00, m_04;
    uint32_t m_08;   // text id
    uint32_t m_0c;
    int      m_10;   // entry count
    uint32_t m_14;
    char*    m_18;   // 0x20-byte entries
};

// @func 0x00323410
const void* sub_0323410(Unk_MenuDataSource* p)
{
    const void* table = LookupPointer(0x8833f04);
    if (!table)
        return nullptr;
    int index = at<int>(p, 0x218);
    // Original checks only the upper bound.
    if (index >= *(const int*)table)
        return nullptr;
    return &(*(Unk_8833f04Row* const*)((const char*)table + 8))[index];
}

// Slot +0x028
// @func 0x00323450
void sub_0323450(Unk_MenuDataSource* p)
{
    int& count = at<int>(p, 0x210);
    count = 0;
    const Unk_8833f04Row* table = (const Unk_8833f04Row*)sub_0323410(p);
    if (!table)
        return;
    for (int i = 0; i < table->m_10; ++i) {
        if (at<int>(p, 0x210) >= 64)
            break;
        using Query = bool (*)(void*);
        bool filter = at<Query*>(g_156a488, 0)[7](g_156a488);
        char* row = table->m_18 + ptrdiff_t(i) * 0x20;
        if (!filter || row[0x18])
            at<void*>(p, 0x10 + ptrdiff_t(count++) * 8) = row;
    }
}

// Slot +0x040
// @func 0x00323530
const char* sub_0323530(Unk_MenuDataSource* p)
{
    const Unk_8833f04Row* row = (const Unk_8833f04Row*)sub_0323410(p);
    return row && p->vf_150() ? text(row->m_08) : "";
}

// Slot +0x058
// @func 0x003235b0
const char* sub_03235b0(Unk_MenuDataSource* p, int index, int column)
{
    if (index < 0 || index >= at<int>(p, 0x210) || !sub_0323410(p))
        return "";
    void* row = at<void*>(p, 0x10 + ptrdiff_t(index) * 8);
    // Q14: tests written in reverse; 3.8.1 emits equality chains in reverse source order
    if (column == 0) {
        const char* label = sub_0be4d80(&g_1a89460, at<uint32_t>(row, 8));
        return label ? label : "";
    }
    if (column == 2)
        return sub_031e190("%i / %i", index + 1, at<int>(p, 0x210));
    if (column == 5)
        return at<const char*>(row, 0x10);
    return "";
}

// @func 0x00323670
uint32_t sub_0323670(Unk_MenuDataSource* p)
{
    // Category ids; the switch becomes the lookup table at 0x10cbc00.
    switch (at<int>(p, 0x218)) {
    case 0: return 0xe4a6221a;
    case 1: return 0xe9e504c3;
    case 2: return 0xed241974;
    case 3: return 0xf3634971;
    case 4: return 0xf7a254c6;
    case 5: return 0xfae1721f;
    case 6: return 0xfe206fa8;
    case 7: return 0xc66fd215;
    case 8: return 0xc2aecfa2;
    case 9: return 0xa4bd2735;
    case 10: return 0xa07c3a82;
    case 11: return 0xad3f1c5b;
    case 12: return 0xa9fe01ec;
    case 13: return 0xb7b951e9;
    case 14: return 0xb3784c5e;
    case 15: return 0xbe3b6a87;
    case 16: return 0xbafa7730;
    }
    return 0;
}

// Slot +0x150
// @func 0x00323690
bool sub_0323690(Unk_MenuDataSource* p)
{
    if (at<int>(p, 0x218) != 15 && sub_0810ac0().m_value == g_1647ac4.m_value)
        return false;
    if (at<int>(p, 0x218) == 15 && sub_0810ac0().m_value != g_1647ac4.m_value)
        return false;
    if (!sub_031e3c0(p))
        return false;
    auto flags = sub_0033f10(g_1518510, sub_0323670(p));
    return (flags.m_00 & 1) || g_156942a;
}

// Slot +0x040
// @func 0x00323750
const char* sub_0323750(Unk_MenuDataSource* p)
{
    if (at<int>(p, 0x10) == 5) {
        bool active = sub_0314600(g_158d680);
        if (g_15dee08[0x32] || !active || sub_0056a20(g_156a488, 0x4400))
            return "";
    }
    if (at<int>(p, 0x10) == 17) {
        bool active = sub_0314600(g_158d680);
        if (g_15dee08[0x32] || !active || (at<uint8_t>(sub_09b0ec0(g_1524a70.field_00), 0x1cc) & 8))
            return "";
    }
    if (at<int>(p, 0x10) == 16 && !sub_0056a20(g_156a488, 0x4400))
        return "";
    if (!p->vf_150()) {
        switch (at<int>(p, 0x10)) {
        case 0: case 6: case 10: case 11: case 12: case 13: break;
        default: return "";
        }
    }
    return sub_031e350(p);
}

// Slot +0x098
// @func 0x00323880
void sub_0323880(Unk_MenuDataSource* p)
{
    return;
}

static inline Unk_ProductConfig* menuProduct()
{
    return sub_09b0ec0(reinterpret_cast<Unk_GameIface*>(g_156a488));
}

// Slot +0x028
// @func 0x00323890
void sub_0323890(Unk_MenuDataSource* p)
{
    bool& enabled = at<bool>(p, 0x14);
    // Switch decoded from 0x10cb860, secondary table at 0x10cb8d0.
    switch (at<int>(p, 0x10)) {
    case 1: {
        enabled = g_156942a || g_1569429;
        Unk_ChapterCollector chapters;
        collectCurrentStory(chapters);
        for (uint32_t i = 0; i < chapters.m_count; ++i) {
            if (chapters.m_groups[i].m_unlocked) {
                enabled = true;
                break;
            }
        }
        break;
    }
    case 3: case 4: {
        if (!sub_0314600(g_158d680)) {
            enabled = false;
            break;
        }
        if (g_156942a || g_1569428) {
            enabled = true;
            break;
        }
        enabled = false;
        uint32_t story = sub_0810ac0().m_value;
        GameTaskSubnodeCollection nodes;
        sub_0837fb0(&nodes, &story, true);
        for (uint32_t i = 0; i < nodes.m_numTaskSubnodes; ++i) {
            if (nodes.m_subnodes[i]->field_6a >= 0) {
                enabled = true;
                break;
            }
        }
        break;
    }
    case 6: {
        enabled = false;
        void* table = (void*)LookupPointerOrDefault(0xd6ecfddc, nullptr);
        if (!table)
            break;
        uint32_t story = g_1647ac0.m_value;
        GameTaskSubnodeCollection nodes;
        sub_0837fb0(&nodes, &story, true);
        for (int i = 0; i < at<int>(table, 0); ++i) {
            uint32_t id = at<uint32_t>(at<void*>(table, 8), ptrdiff_t(i) * 16 + 8);
            auto* node = sub_08380a0(&nodes, id);
            if (sub_031e110(node) && (node->field_6a >= 0 || g_156942a || g_1569428)) {
                enabled = true;
                break;
            }
        }
        break;
    }
    case 7:
        enabled = g_saveMgr.sub_080b1e0(1u << (sub_0810ac0().m_value & 31)) != 0;
        break;
    case 9: case 10: case 11: case 12: case 13: {
        Unk_ChapterCollector chapters;
        collectCurrentStory(chapters);
        // The vectorized reduction at 0x32390d is a signed minimum over +0x1c.
        int minimum = chapters.m_stopChapter;
        for (uint32_t i = 0; i < chapters.m_count; ++i) {
            int value = chapters.m_groups[i].m_minValidChapter;
            if (value < minimum)
                minimum = value;
        }
        switch (at<int>(p, 0x10)) {
        case 9: enabled = minimum >= 0 || g_156942a; break;
        case 10: enabled = minimum > 1; break;
        case 11: enabled = minimum > 2; break;
        case 12: enabled = minimum > 3; break;
        case 13: enabled = minimum > 4; break;
        }
        break;
    }
    case 14:
        enabled = g_15dee08[0x32] && sub_0314600(g_158d680) && !g_15dee08[0x30];
        if (at<int>(menuProduct(), 0x1b4) != 2)
            enabled = false;
        break;
    case 17:
        enabled = sub_078dba0("world-lab-movies") && sub_078de70();
        break;
    case 18: enabled = sub_0314600(g_158d680); break;
    case 19: enabled = sub_0810ac0().m_value == g_1647ac4.m_value; break;
    case 20: enabled = sub_0810ac0().m_value != g_1647ac4.m_value; break;
    case 21: enabled = sub_006ef60(g_156aed8, 4); break;
    case 22:
        enabled = true;
        if ((at<uint8_t>(g_1520720, 8) & 1) && sub_0791870())
            enabled = false;
        break;
    case 23: enabled = !(at<uint32_t>(menuProduct(), 0x1cc) & 8); break;
    case 24: case 25: enabled = (at<uint8_t>(menuProduct(), 0x1cc) & 8) != 0; break;
    case 26:
        // The false path leaves the previous value untouched.
        if ((at<uint8_t>(menuProduct(), 0x1cc) & 8) && at<int>(sub_03a6f50(g_15c1f80), 0x1ea8) > 0)
            enabled = true;
        break;
    case 27:
        enabled = true;
        if ((at<uint8_t>(menuProduct(), 0x1cc) & 8) && at<int>(sub_03a6f50(g_15c1f80), 0x1ea8) > 0)
            enabled = false;
        break;
    default:
        enabled = true;
    }
}

// Slot +0x028
// @func 0x00324100
void sub_0324100(Unk_MenuDataSource* p)
{
    sub_0323890(p);
    at<bool>(p, 0x14) = true;
}

// Slot +0x040
// @func 0x00324120
const char* sub_0324120(Unk_MenuDataSource* p)
{
    if (!g_1647ab8)
        return "";
    if (g_16e45e0.sub_098bcf0())
        return text(0x2edbfec0);
    return text(0x626d7b6c);
}

// Slot +0x040
// @func 0x00324170
const char* sub_0324170(Unk_MenuDataSource* p)
{
    if (at<bool>(p, 0x2c))
        return sub_031e350(p);
    if (at<uint32_t>(p, 0x28) - 1 < 6)
        return "";
    return sub_031e350(p);
}

// Slot +0x028
// @func 0x003241d0
void sub_03241d0(Unk_MenuDataSource* p)
{
    bool& enabled = at<bool>(p, 0x2c);
    switch (at<int>(p, 0x28)) {
    case 0:
        enabled = sub_00571c0(g_156a488, 0, 1);
        // Each call is made, even when an earlier bit was present.
        for (uint32_t i = 1; i < 6; ++i)
            enabled |= sub_00571c0(g_156a488, i, 1);
        break;
    case 1: enabled = sub_0314600(g_158d680); break;
    case 2: enabled = at<int>(g_156a488, 0x2f30) < 2; break;
    case 3: case 4: enabled = at<int>(g_156a488, 0x2f30) < 4; break;
    case 5: enabled = sub_0314600(g_158d680) && sub_006ef60(g_156aed8, 0); break;
    case 6: enabled = at<int>(g_156a488, 0x2f30) < 5; break;
    case 7: enabled = at<bool>(g_181a770, 0x7da); break;
    default: enabled = true;
    }
}

// Slot +0x058
// @func 0x00324320
const char* sub_0324320(Unk_MenuDataSource* p, int index, int column)
{
    if (column)
        return "";
    switch (index) {
    case 0: return text(0xc07f185f);
    case 1: return text(0x461748d6);
    case 2: return text(0xed7fc910);
    case 3: return text(0xb0a09a11);
    case 4: return text(0x36c8ca98);
    case 5: return text(0xfd488490);
    default: return "";
    }
}

// Slot +0x048
// @func 0x003243b0
int sub_03243b0(Unk_MenuDataSource* p)
{
    return at<int>(g_156a488, 0x34d0) ? at<int>(g_156a488, 0x2f30) : 1;
}

// Slot +0x0b8
// @func 0x003243d0
bool sub_03243d0(Unk_MenuDataSource* p)
{
    return true;
}

// Slot +0x050
// @func 0x003243e0
int sub_03243e0(Unk_MenuDataSource* p)
{
    return at<int>(g_156a488, 0x34d0) ? at<int>(g_156a488, 0x2f30) : 5;
}

// Slot +0x020
// @func 0x00324400
void sub_0324400(Unk_MenuDataSource* p)
{
    if (!sub_0314600(g_158d680) && at<int>(g_156a488, 0x3514) == -1)
        at<int>(g_156a488, 0x3514) = at<int>(g_156a488, 0x2f30);
}

// Slot +0x040
// @func 0x00324440
const char* sub_0324440(Unk_MenuDataSource* p)
{
    uint32_t id = at<uint32_t>(p, 8);
    if (!id)
        return "";
    if (id == 0xbdb14168)
        return " ";
    return sub_0be50f0(&g_1a89460, id);
}

// Slot +0x070
// @func 0x00324470
void* sub_0324470(void* out, Unk_MenuDataSource* p)
{
    at<uint32_t>(out, 0) = 0;
    // Bytes 4..7 are untouched in the original.
    memset((char*)out + 8, 0, 0x14);
    at<uint32_t>(out, 0x1c) = 0xffffffff;
    // INFERRED: float. The original keeps this zero a separate dword store; an integer zero would be
    // merged with the -1 at +0x1c.
    at<float>(out, 0x20) = 0.0f;
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = 1.0f;
    return out;
}

// Slot +0x058
// @func 0x003244b0
const char* sub_03244b0(Unk_MenuDataSource* p, int index, int column)
{
    return column ? "" : sub_031e190("|T| %s", text(0x2a6891c3));
}

// Slot +0x050
// @func 0x003244f0
int sub_03244f0(Unk_MenuDataSource* p)
{
    using Query = bool (*)(void*);
    Query query = at<Query*>(g_156a488, 0)[4];
    return -(int)query(g_156a488);
}

// Slot +0x078
// @func 0x00324510
uint32_t sub_0324510(Unk_MenuDataSource* p, int index, uint32_t key)
{
    return 9;
}

// Slot +0x148
// @func 0x00324520
uint32_t sub_0324520(Unk_MenuDataSource* p, int index)
{
    return 0x2be77c25;
}

// Slot +0x058
// @func 0x00324530
const char* sub_0324530(Unk_MenuDataSource* p, int index, int column)
{
    return column ? "" : sub_0be50f0(&g_1a89460, !index ? at<uint32_t>(p, 0x14) : at<uint32_t>(p, 0x1c));
}

// Slot +0x040
// @func 0x00324560
const char* sub_0324560(Unk_MenuDataSource* p)
{
    char buf[256];
    uint32_t id = at<uint32_t>(p, 8);
    switch (id) {
    case 0: case 0x559bd1cb: return "";
    case 0xbdb14168: return " ";
    case 0xbde6ab5b: {
        char value[64];
        sub_0bea390(value, 64, at<int>(g_15dee08, 0x4c0));
        sub_0be51e0(&g_1a89460, buf, 256, at<uint32_t>(p, 8), value, nullptr, nullptr);
        break;
    }
    case 0x3230482e: {
        const char* name = text(g_1a89630.m_languages[g_1a89630.m_current[2]].m_nameId);
        sub_0be51e0(&g_1a89460, buf, 256, 0x3230482e, name, nullptr, nullptr);
        break;
    }
    default: return text(id);
    }
    return sub_031e190("%s", buf);
}

// Slot +0x070
// @func 0x00324690
void* sub_0324690(void* out, Unk_MenuDataSource* p)
{
    Unk_HudTexRef ref = sub_0af54e0(at<uint32_t>(p, 0x24), 0);
    at<int>(out, 0) = 5;
    at<void*>(out, 8) = nullptr;
    at<uint32_t>(out, 0x10) = 0;
    memcpy((char*)out + 0x14, &ref, 12);
    at<float>(out, 0x20) = 0.0f; // INFERRED: float, as in the other +0x070 slots
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = 1.0f;
    return out;
}

// @func 0x003246e0
void sub_03246e0(void* p, int seconds)
{
    uint32_t now = g_156a480->field_130;
    at<uint32_t>(p, 0x10) = now;
    at<uint32_t>(p, 0x14) = now + int(float(seconds) * 300.0f);
}

// @func 0x00324710
bool sub_0324710(void* p)
{
    return int(g_156a480->field_130) > at<int>(p, 0x14);
}

// Slot +0x040
// @func 0x00324730
const char* sub_0324730(Unk_MenuDataSource* p)
{
    int remaining = int(at<uint32_t>(p, 0x14) - g_156a480->field_130);
    int seconds = int(float(remaining) / 300.0f);
    sub_0be5380(&g_1a89460, g_1590270, 0x400, at<uint32_t>(p, 8), (seconds < 0 ? 0 : seconds) + 1, 0);
    return g_1590270;
}

// @func 0x00324790
void sub_0324790(void* p, int* value)
{
    at<int*>(p, 0x10) = value;
}

// Slot +0x050
// @func 0x003247a0
int sub_03247a0(Unk_MenuDataSource* p)
{
    return 99;
}

// Slot +0x000
// @func 0x003247b0
int sub_03247b0(Unk_MenuDataSource* p)
{
    int* value = at<int*>(p, 0x10);
    return value ? *value : 0;
}

// Slot +0x040
// @func 0x003247c0
const char* sub_03247c0(Unk_MenuDataSource* p)
{
    if (at<int>(p, 0x10))
        return sub_0be50f0(&g_1a89460, 0x73546ae2);
    return sub_0be50f0(&g_1a89460, 0xad9f50d9);
}

// Slot +0x000
// @func 0x003247f0
int sub_03247f0(Unk_MenuDataSource* p)
{
    return int(unit(float(at<uint32_t>(g_15dee08, 0x4a4)) / 55.0f) * 100.0f + 0.5f);
}

// Slot +0x040
// @func 0x00324830
const char* sub_0324830(Unk_MenuDataSource* p)
{
    return sub_0be50f0(&g_1a89460, 0x3f1bdcc5);
}

// Slot +0x000
// @func 0x00324850
int sub_0324850(Unk_MenuDataSource* p)
{
    return at<int>(g_15dee08, 0x4b0);
}

// Slot +0x028
// @func 0x00324860
void sub_0324860(Unk_MenuDataSource* p)
{
    sub_0324880(&g_1590a78, g_1590a78.m_00, g_1590a78.m_04);
}

// @func 0x00324880
void sub_0324880(Unk_1590a78* list, int group, int index)
{
    void* row = lookupGroup(group);
    if (!row)
        return;
    list->m_208 = 0;
    list->m_00 = group;
    for (int i = 0; i < 64 && i < at<int>(row, 8); ++i) {
        void* item = at<char*>(row, 0x10) + i * 0x28;
        if (includeItem(item))
            list->m_08[list->m_208++] = item;
    }
    selectItem(list, index);
}

// Slot +0x058
// @func 0x003249f0
const char* sub_03249f0(Unk_MenuDataSource* p, int index, int column)
{
    void* group = lookupGroup(index);
    if (!group)
        return "";
    if (column == 0)
        return text(at<uint32_t>(group, 4));
    if (column != 1)
        return "";
    int total, selected;
    sub_0324aa0(&g_1590a78, index, &total, &selected);
    return sub_031e190("%i/%i", selected, total);
}

// @func 0x00324aa0
void sub_0324aa0(Unk_1590a78* list, int group, int* total, int* selected)
{
    *total = 0;
    *selected = 0;
    void* row = lookupGroup(group);
    if (!row)
        return;
    for (int i = 0; i < at<int>(row, 8); ++i) {
        void* item = at<char*>(row, 0x10) + ptrdiff_t(i) * 0x28;
        if (includeItem(item)) {
            ++*total;
            if (sub_0033d40(g_1518510, item))
                ++*selected;
        }
    }
}

// Slot +0x050
// @func 0x00324bb0
int sub_0324bb0(Unk_MenuDataSource* p)
{
    const int* count = (const int*)LookupPointer(0x855a9c58);
    return count ? *count - 1 : -1;
}

// Slot +0x000
// @func 0x00324be0
int sub_0324be0(Unk_MenuDataSource* p)
{
    return g_1590a78.m_00;
}

// Slot +0x008
// @func 0x00324bf0
void sub_0324bf0(Unk_MenuDataSource* p, int group)
{
    sub_0324880(&g_1590a78, group, 0);
}

// Slot +0x050
// @func 0x00324c00
int sub_0324c00(Unk_MenuDataSource* p)
{
    return g_1590a78.m_208 - 1;
}

// Slot +0x000
// @func 0x00324c10
int sub_0324c10(Unk_MenuDataSource* p)
{
    return g_1590a78.m_04;
}

// Slot +0x008
// @func 0x00324c20
void sub_0324c20(Unk_MenuDataSource* p, int index)
{
    selectItem(&g_1590a78, index);
}

// Slot +0x040
// @func 0x00324c70
const char* sub_0324c70(Unk_MenuDataSource* p)
{
    void* row = lookupGroup(g_1590a78.m_00);
    return row ? text(at<uint32_t>(row, 4)) : "";
}

// Slot +0x058
// @func 0x00324cd0
const char* sub_0324cd0(Unk_MenuDataSource* p, int index, int column)
{
    if (index < 0 || index >= g_1590a78.m_208)
        return "";
    void* item = g_1590a78.m_08[index];
    if (!item || at<bool>(item, 0x18))
        return "";
    uint64_t flags = sub_0033f90(g_1518510, item).m_00;
    if (column == 0)
        return text(at<uint32_t>(item, 0xc));
    if (column == 3)
        return sub_031e190("%s", text(at<uint32_t>(item, 0x10)));
    if (column != 1)
        return "";
    if (flags & (1ull << 40))
        return text(0xe99dd4d4);
    if (flags & 1)
        return text(0x58541416);
    int value = at<int>(item, 0x14);
    if (!value)
        return text(0xbe3e37dc);
    char number[64];
    sub_0bea390(number, 64, value);
    return sub_031e190("%s%s", text(0x9b5b3c66), number);
}

// @func 0x00324e00
const char* sub_0324e00(Unk_MenuDataSource* p)
{
    return sub_0be50f0(&g_1a89460, at<uint32_t>(p, 0xc));
}

// @func 0x00324e10
const char* sub_0324e10(void* item)
{
    int value = at<int>(item, 0x14);
    if (!value)
        return text(0xbe3e37dc);
    char number[64];
    sub_0bea390(number, 64, value);
    return sub_031e190("%s%s", text(0x9b5b3c66), number);
}

// @func 0x00324e80
const char* sub_0324e80(void* item, bool brief)
{
    const char* description = text(at<uint32_t>(item, 0x10));
    if (brief)
        return sub_031e190("%s", description);
    Unk_0033f90 flags = sub_0033f90(g_1518510, item);
    char extra[256];
    extra[0] = 0;
    const char* detail = nullptr;
    if (flags.m_00 & (1u << 24)) {
        void* rule = at<void*>(item, 0x20);
        detail = "";
        switch (at<int>(rule, 0)) {
        case 1: {
            Unk_ChapterCollector chapters;
            collectCurrentStory(chapters);
            for (int i = 0; i < 32; ++i) {
                const Unk_ChapterGroup& group = chapters.m_groups[i];
                if (!group.m_pLast || !group.m_pFirst)
                    break;
                if (group.m_pLast->m_id == at<uint32_t>(rule, 4)) {
                    const char* prefix = text(0xdf973526);
                    detail = sub_031e190("%s %s %i", prefix, text(0x0b503d4a), i + 1);
                    break;
                }
                if (i == 31)
                    detail = text(0xd5f090c0);
            }
            break;
        }
        case 2: {
            uint32_t ids[] = {0xc07f185f, 0x461748d6, 0xed7fc910, 0xb0a09a11, 0x36c8ca98};
            const char* prefix = text(0xec52d3b2);
            detail = sub_031e190("%s %s", prefix, text(ids[at<int>(rule, 8)]));
            break;
        }
        case 3: detail = text(0xd5f090c0); break;
        case 5:
            if (at<int>(rule, 8) == 2)
                detail = text(0xefe4b738);
            break;
        }
    } else if ((flags.m_00 & 0x100000001ull) == 0x100000001ull) {
        if ((flags.m_08 & 1) && sub_0314600(g_158d680))
            detail = text(0xb7e08e1c);
    } else if (!(flags.m_00 & 0x10001)) {
        detail = text(0x0a1101bd);
    }
    // As in the original, a full-length copy has no explicit terminator.
    if (detail)
        strncpy(extra, detail, sizeof(extra));
    if (!extra[0])
        return sub_031e190("%s", description);
    return description[0] ? sub_031e190("%s\n%s", description, extra) : sub_031e190("%s", extra);
}

// Icon entry for slot +0x070 (0x325140): kind at +0, colour at +0x24.
static inline void* iconItem(void* out, int kind, uint32_t colour)
{
    at<int>(out, 0) = kind;
    // Bytes 4..7 are untouched in the original.
    memset((char*)out + 8, 0, 0x14);
    at<uint32_t>(out, 0x1c) = 0xffffffff;
    at<float>(out, 0x20) = 0.0f; // INFERRED: float, as in the other +0x070 slots
    at<uint32_t>(out, 0x24) = colour;
    at<float>(out, 0x28) = 1.0f;
    return out;
}

// Slot +0x070
// @func 0x00325140
void* sub_0325140(void* out, Unk_MenuDataSource* p, int index, uint32_t key)
{
    if (key == 0xf5a294f3) {
        void* item = visibleItem(index);
        if (item && (sub_0033f90(g_1518510, item).m_00 & 0x1000000))
            return iconItem(out, 54, 0xffffffff);
        return iconItem(out, 30, 0);
    }
    return iconItem(out, 0, 0xffffffff);
}

// Slot +0x0f8
// @func 0x00325200
float sub_0325200(Unk_MenuDataSource* p, int index)
{
    void* item = visibleItem(index);
    return item && (sub_0033f90(g_1518510, item).m_00 & 0x1000000) ? 0.6f : 1.0f;
}

// Slot +0x040
// @func 0x00325260
const char* sub_0325260(Unk_MenuDataSource* p)
{
    void* item = sub_0033c20(g_1518510, g_1518510[0]);
    if (!item)
        return "";
    switch (at<int>(p, 0x10)) {
    case 0: return text(at<uint32_t>(item, 0xc));
    case 1: return sub_0324e10(item);
    case 2: {
        char time[64];
        sub_0be54e0(&g_1a89460, time, 64, 0xc0871041, int(sub_0837b50()), false);
        const char* first = text(0xa7302d6a);
        const char* second = text(0xaa730bb3);
        return sub_031e190("%s %s%s %s", first, time, second, text(0xfa5e9cfb));
    }
    default: return "";
    }
}

// Slot +0x058
// @func 0x003253b0
const char* sub_03253b0(Unk_MenuDataSource* p, int index, int column)
{
    void* item = sub_0033c20(g_1518510, g_1518510[0]);
    return item ? sub_0324e80(item, false) : "";
}

// Slot +0x058
// @func 0x003253f0
const char* sub_03253f0(Unk_MenuDataSource* p, int index, int column)
{
    return column == 1 ? sub_0be50f0(&g_1a89460, at<uint32_t>(p, 0x10)) : "";
}

// Slot +0x070
// @func 0x00325410
void* sub_0325410(void* out, Unk_MenuDataSource* p, int index, uint32_t key)
{
    return menuImage(out, g_16e6300.sub_0994640("logo/Uncharted3-logo-small-color"));
}

// Slot +0x070
// @func 0x00325470
void* sub_0325470(void* out, Unk_MenuDataSource* p, int index, uint32_t key)
{
    const char* lang = g_1a89630.m_languages[g_1a89630.m_current[1]].field_20;
    char name[64];
    snprintf(name, 64, "controller/t1-controller-layout-%s", lang && *lang ? lang : "eng");
    return menuImage(out, g_16e6300.sub_0994640(name));
}

// @func 0x00325510
void sub_0325510(void* p, uint32_t id)
{
    at<uint32_t>(p, 8) = id;
    at<uint32_t>(p, 0xc) = 0;
    at<float*>(p, 0x10) = &at<float>(g_181a770, 0x3fc);
    at<int>(p, 0x18) = 10;
    at<float>(p, 0x1c) = 0.0f;
    at<float>(p, 0x20) = 50.0f;
    at<float>(p, 0x24) = 100.0f;
    at<void**>(p, 0) = vt_14a8f98 + 2;
}

// Slot +0x008
// @func 0x00325560
void sub_0325560(Unk_MenuDataSource* p, int value)
{
    sub_031efd0(p, value);
    sub_0b3a670(at<float>(g_181a770, 0x3fc));
}

// Slot +0x070
// @func 0x00325610
void* sub_0325610(void* out, Unk_MenuDataSource* p, int index, uint32_t key)
{
    if (key)
        return menuImage(out, nullptr);
    char name[64];
    snprintf(name, 64, "misc/background_dig_ps4");
    return menuImage(out, g_16e6300.sub_0994640(name));
}

// Slot +0x078
// @func 0x003256b0
uint32_t sub_03256b0(Unk_MenuDataSource* p, int index, uint32_t key)
{
    float progress, eta;
    readProgress(progress, eta);
    if (key == 0xea80b480)
        return uint32_t(int64_t(progress * 1000.0f));
    if (key == 0x11e72dd1)
        return uint32_t(int64_t(eta * 1000.0f));
    return 0;
}

// Slot +0x058
// @func 0x00325700
const char* sub_0325700(Unk_MenuDataSource* p, int index, int column)
{
    float progress, eta;
    sub_0791780((uint32_t*)&progress, (uint32_t*)&eta);
    char buf[256];
    // Q14: cases written in reverse; 3.8.1 emits small switches in reverse source order
    const char* result = nullptr;
    switch (uint32_t(index)) {
    case 0x11e72dd1:
        sub_0be5750(&g_1a89460, buf, 256, 0x4431ed62, uint32_t(int64_t(eta)));
        result = sub_031e190("%s", buf);
        break;
    case 0x5c3cf28f:
        result = text(0x01ce1b2b);
        break;
    case 0x2f418450:
        sub_0bea7c0(buf, 64, progress * 100.0f, 2);
        result = sub_031e190(buf);
        break;
    }
    return result;
}

// Slot +0x000
// @func 0x003257d0
int sub_03257d0(Unk_MenuDataSource* p)
{
    float progress, eta;
    readProgress(progress, eta);
    return int(progress * 100.0f + 0.5f);
}

// Slot +0x058
// INFERRED: 0x60-byte rows of the module table LookupPointerInModule(0x9353ed16, 0x863652c5)
// (rows at +0x48). File-local overlay: only 0x325810 reads them.
struct Unk_9353ed16Row
{
    uint8_t         m_00[0x30];
    const uint32_t* m_30;   // points to the text id
    uint8_t         m_38[0x28];
};

// @func 0x00325810
const char* sub_0325810(Unk_MenuDataSource* p, int index, int column)
{
    const uint8_t* values = reinterpret_cast<const uint8_t*>(p) + 0x14;
    switch (column) {
    case 0: {
        if (index >= at<int8_t>(p, 0x94))
            return "";
        void* table = (void*)LookupPointerInModule(0x9353ed16, 0x863652c5);
        if (!table)
            return "";
        return text(*at<Unk_9353ed16Row*>(table, 0x48)[values[index]].m_30);
    }
    case 1: {
        uint8_t value = values[index];
        uint32_t stat = sub_0be8750(0xf14ce6d1, value >> 5, true);
        return GetStatBit(g_15eed78, value & 31, stat) ? "" : text(0x09e55b5a);
    }
    }
    return "";
}

// Slot +0x028
// @func 0x003258c0
void sub_03258c0(Unk_MenuDataSource* p)
{
    int8_t& count = at<int8_t>(p, 0x94);
    if (at<bool>(g_156a488, 0x33fd)) {
        void* table = (void*)LookupPointerInModule(0x9353ed16, 0x863652c5);
        if (table) {
            // Original bypasses the normal 128-entry limit in this branch.
            uint32_t i = 0;
            while (i < at<uint32_t>(table, 0x40)) {
                at<uint8_t>(p, 0x14 + ptrdiff_t(i)) = uint8_t(i);
                ++i;
            }
            count = int8_t(at<uint32_t>(table, 0x40));
        }
        return;
    }
    const uint32_t ids[] = {0x77eb55c2, 0x732a4875, 0x7e696eac, 0x7aa8731b};
    int32_t bits[4];
    for (int i = 0; i < 4; ++i) {
        int32_t value = 0;
        sub_04f4990(g_15eed78, &value, ids[i]);
        bits[i] = value;
    }
    count = 0;
    void* table = (void*)LookupPointerInModule(0x9353ed16, 0x863652c5);
    if (!table)
        return;
    int n = at<int>(table, 0x40);
    for (int i = 0; i < n && i < 128; ++i) {
        switch (at<uint32_t>(at<void*>(table, 0x48), i * 0x60)) {
        case 0x88c8cd09: case 0xba84686b: case 0xd8261669: case 0x0e5e019f:
        case 0x21056c8b: case 0xe092d544: case 0xf3f0c842: case 0x76f0e40d:
            continue;
        case 0x2fec8f59: case 0x3a2776d3: case 0x25675fd0: case 0xf2d48c96: case 0x3cbea4a7:
            break;
        default:
            if (!(bits[i / 32] & (1u << (i & 31))))
                continue;
        }
        at<uint8_t>(p, 0x14 + count++) = uint8_t(i);
    }
}

// Slot +0x078
// @func 0x00325b10
uint32_t sub_0325b10(Unk_MenuDataSource* p, int index, uint32_t key)
{
    return key ? 0 : (reinterpret_cast<const uint8_t*>(p) + 0x14)[index];
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325b20
void sub_0325b20(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325b30
void sub_0325b30(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x070
// @func 0x00325b40
void* sub_0325b40(void* out, Unk_MenuDataSource* p)
{
    at<uint32_t>(out, 0) = 0;
    // Bytes 4..7 are untouched in the original.
    memset((char*)out + 8, 0, 0x14);
    at<uint32_t>(out, 0x1c) = 0xffffffff;
    // INFERRED: float. The original keeps this zero a separate dword store; an integer zero would be
    // merged with the -1 at +0x1c.
    at<float>(out, 0x20) = 0.0f;
    at<uint32_t>(out, 0x24) = 0xffffffff;
    at<float>(out, 0x28) = 1.0f;
    return out;
}

// Slot +0x000
// @func 0x00325b80
int sub_0325b80(Unk_MenuDataSource* p)
{
    return *at<int*>(p, 0x10);
}

// Slot +0x008
// @func 0x00325b90
void sub_0325b90(Unk_MenuDataSource* p, int value)
{
    *at<int*>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325ba0
void sub_0325ba0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325bb0
void sub_0325bb0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x048
// @func 0x00325bc0
int sub_0325bc0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x18);
}

// Slot +0x050
// @func 0x00325bd0
int sub_0325bd0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x1c);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325be0
void sub_0325be0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325bf0
void sub_0325bf0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x150
// @func 0x00325c00
bool sub_0325c00(Unk_MenuDataSource* p)
{
    return at<bool>(p, 0x2c);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325c10
void sub_0325c10(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325c20
void sub_0325c20(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x050
// @func 0x00325c30
int sub_0325c30(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x18);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325c40
void sub_0325c40(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325c50
void sub_0325c50(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325c60
void sub_0325c60(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325c70
void sub_0325c70(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325c80
void sub_0325c80(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325c90
void sub_0325c90(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325ca0
void sub_0325ca0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325cb0
void sub_0325cb0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x050
// @func 0x00325cc0
int sub_0325cc0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x14);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325cd0
void sub_0325cd0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325ce0
void sub_0325ce0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325cf0
void sub_0325cf0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325d00
void sub_0325d00(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x050
// @func 0x00325d10
int sub_0325d10(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x20) - 1;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325d20
void sub_0325d20(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325d30
void sub_0325d30(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325d40
void sub_0325d40(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325d50
void sub_0325d50(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325d60
void sub_0325d60(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325d70
void sub_0325d70(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x048
// @func 0x00325d80
int sub_0325d80(Unk_MenuDataSource* p)
{
    return 0;
}

// Slot +0x050
// @func 0x00325d90
int sub_0325d90(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x1c) - 1;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325da0
void sub_0325da0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325db0
void sub_0325db0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325dc0
void sub_0325dc0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325dd0
void sub_0325dd0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325de0
void sub_0325de0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325df0
void sub_0325df0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x050
// @func 0x00325e00
int sub_0325e00(Unk_MenuDataSource* p)
{
    return 3;
}

// Slot +0x000
// @func 0x00325e10
int sub_0325e10(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325e20
void sub_0325e20(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325e30
void sub_0325e30(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x00325e40
void sub_0325e40(Unk_MenuDataSource* p)
{
    at<int>(p, 0x10) = 0;
}

// Slot +0x000
// @func 0x00325e50
int sub_0325e50(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x00325e60
void sub_0325e60(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325e70
void sub_0325e70(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325e80
void sub_0325e80(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x050
// @func 0x00325e90
int sub_0325e90(Unk_MenuDataSource* p)
{
    return at<int8_t>(p, 0x94) - 1;
}

// Slot +0x000
// @func 0x00325ea0
int sub_0325ea0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x00325eb0
void sub_0325eb0(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325ec0
void sub_0325ec0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325ed0
void sub_0325ed0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x00325ee0
void sub_0325ee0(Unk_MenuDataSource* p)
{
    at<int>(p, 0x10) = 0;
}

// Slot +0x000
// @func 0x00325ef0
int sub_0325ef0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x00325f00
void sub_0325f00(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325f10
void sub_0325f10(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325f20
void sub_0325f20(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x00325f30
void sub_0325f30(Unk_MenuDataSource* p)
{
    at<int>(p, 0x10) = 0;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325f40
void sub_0325f40(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325f50
void sub_0325f50(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x000
// @func 0x00325f60
int sub_0325f60(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x00325f70
void sub_0325f70(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325f80
void sub_0325f80(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325f90
void sub_0325f90(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x00325fa0
void sub_0325fa0(Unk_MenuDataSource* p)
{
    at<int>(p, 0x10) = 0;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325fb0
void sub_0325fb0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325fc0
void sub_0325fc0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x150
// @func 0x00325fd0
bool sub_0325fd0(Unk_MenuDataSource* p)
{
    return at<bool>(p, 0x14);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00325fe0
void sub_0325fe0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00325ff0
void sub_0325ff0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x000
// @func 0x00326000
int sub_0326000(Unk_MenuDataSource* p)
{
    return *at<int*>(p, 0x10);
}

// Slot +0x008
// @func 0x00326010
void sub_0326010(Unk_MenuDataSource* p, int value)
{
    *at<int*>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326020
void sub_0326020(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326030
void sub_0326030(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326040
void sub_0326040(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326050
void sub_0326050(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x000
// @func 0x00326060
int sub_0326060(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x00326070
void sub_0326070(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326080
void sub_0326080(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326090
void sub_0326090(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x050
// @func 0x003260a0
int sub_03260a0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x1c) != 0;
}

// Slot +0x148
// @func 0x003260b0
uint32_t sub_03260b0(Unk_MenuDataSource* p, int index)
{
    return !index ? at<uint32_t>(p, 0x18) : at<uint32_t>(p, 0x20);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x003260d0
void sub_03260d0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x003260e0
void sub_03260e0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x003260f0
void sub_03260f0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326100
void sub_0326100(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326110
void sub_0326110(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326120
void sub_0326120(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x050
// @func 0x00326130
int sub_0326130(Unk_MenuDataSource* p)
{
    return 100;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326140
void sub_0326140(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326150
void sub_0326150(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x050
// @func 0x00326160
int sub_0326160(Unk_MenuDataSource* p)
{
    return 100;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326170
void sub_0326170(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326180
void sub_0326180(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x00326190
void sub_0326190(Unk_MenuDataSource* p)
{
    p->vf_008(0);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x003261a0
void sub_03261a0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x003261b0
void sub_03261b0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x003261c0
void sub_03261c0(Unk_MenuDataSource* p)
{
    p->vf_008(0);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x003261d0
void sub_03261d0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x003261e0
void sub_03261e0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x003261f0
void sub_03261f0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326200
void sub_0326200(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326210
void sub_0326210(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326220
void sub_0326220(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326230
void sub_0326230(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326240
void sub_0326240(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326250
void sub_0326250(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326260
void sub_0326260(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326270
void sub_0326270(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326280
void sub_0326280(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x000
// @func 0x00326290
int sub_0326290(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x003262a0
void sub_03262a0(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x003262b0
void sub_03262b0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x003262c0
void sub_03262c0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x003262d0
void sub_03262d0(Unk_MenuDataSource* p)
{
    at<int>(p, 0x10) = 0;
}

// Slot +0x0c8
// @func 0x003262e0
float sub_03262e0(Unk_MenuDataSource* p)
{
    return 35.0f;
}

// Slot +0x0d0
// @func 0x003262f0
float sub_03262f0(Unk_MenuDataSource* p)
{
    return at<float>(p, 0x620) * g_151b7d8;
}

// Slot +0x0d8
// @func 0x00326310
float sub_0326310(Unk_MenuDataSource* p)
{
    return at<float>(p, 0x620) * g_1590a70;
}

// Slot +0x0e0
// @func 0x00326330
float sub_0326330(Unk_MenuDataSource* p)
{
    const float target = g_151b7dc;
    float t = at<float>(p, 0x620);
    const float rest = 1.0f - t;
    return t * target + rest;
}

// Slot +0x0e8
// @func 0x00326360
bool sub_0326360(Unk_MenuDataSource* p)
{
    return at<float>(p, 0x620) > at<float>(p, 0x624);
}

// Slot +0x0f0
// @func 0x00326380
bool sub_0326380(Unk_MenuDataSource* p)
{
    return at<float>(p, 0x624) > at<float>(p, 0x620);
}

// Slot +0x000
// @func 0x003263a0
int sub_03263a0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x003263b0
void sub_03263b0(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x003263c0
void sub_03263c0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x003263d0
void sub_03263d0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x003263e0
void sub_03263e0(Unk_MenuDataSource* p)
{
    at<int>(p, 0x10) = 0;
}

// Slot +0x0c0
// @func 0x003263f0
float sub_03263f0(Unk_MenuDataSource* p)
{
    return 150.0f;
}

// Slot +0x0c8
// @func 0x00326400
float sub_0326400(Unk_MenuDataSource* p)
{
    return 35.0f;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326410
void sub_0326410(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326420
void sub_0326420(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x0d0
// @func 0x00326430
float sub_0326430(Unk_MenuDataSource* p)
{
    return at<float>(p, 0x14) * g_151b7e0;
}

// Slot +0x0d8
// @func 0x00326450
float sub_0326450(Unk_MenuDataSource* p)
{
    return at<float>(p, 0x14) * g_151b7e4;
}

// Slot +0x0e0
// @func 0x00326470
float sub_0326470(Unk_MenuDataSource* p)
{
    const float target = g_151b7e8;
    float t = at<float>(p, 0x14);
    const float rest = 1.0f - t;
    return t * target + rest;
}

// Slot +0x0e8
// @func 0x003264a0
bool sub_03264a0(Unk_MenuDataSource* p)
{
    return at<float>(p, 0x14) > at<float>(p, 0x18);
}

// Slot +0x0f0
// @func 0x003264b0
bool sub_03264b0(Unk_MenuDataSource* p)
{
    return at<float>(p, 0x18) > at<float>(p, 0x14);
}

// Slot +0x000
// @func 0x003264c0
int sub_03264c0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x003264d0
void sub_03264d0(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x003264e0
void sub_03264e0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x003264f0
void sub_03264f0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x00326500
void sub_0326500(Unk_MenuDataSource* p)
{
    at<int>(p, 0x10) = 0;
}

// Slot +0x0c8
// @func 0x00326510
float sub_0326510(Unk_MenuDataSource* p)
{
    return 35.0f;
}

// Slot +0x150
// @func 0x00326520
bool sub_0326520(Unk_MenuDataSource* p)
{
    int lo = p->vf_048();
    return lo <= p->vf_050();
}

// Slot +0x000
// @func 0x00326550
int sub_0326550(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x00326560
void sub_0326560(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326570
void sub_0326570(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326580
void sub_0326580(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x00326590
void sub_0326590(Unk_MenuDataSource* p)
{
    at<int>(p, 0x10) = 0;
}

// Slot +0x0c8
// @func 0x003265a0
float sub_03265a0(Unk_MenuDataSource* p)
{
    return 35.0f;
}

// Slot +0x150
// @func 0x003265b0
bool sub_03265b0(Unk_MenuDataSource* p)
{
    int lo = p->vf_048();
    return lo <= p->vf_050();
}

// Slot +0x000
// @func 0x003265e0
int sub_03265e0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x10);
}

// Slot +0x008
// @func 0x003265f0
void sub_03265f0(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x10) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326600
void sub_0326600(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x00326610
void sub_0326610(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x00326620
void sub_0326620(Unk_MenuDataSource* p)
{
    at<int>(p, 0x10) = 0;
}

// Slot +0x0c8
// @func 0x00326630
float sub_0326630(Unk_MenuDataSource* p)
{
    return 35.0f;
}

// Slot +0x150
// @func 0x00326640
bool sub_0326640(Unk_MenuDataSource* p)
{
    int lo = p->vf_048();
    return lo <= p->vf_050();
}

// Slot +0x000
// @func 0x00326670
int sub_0326670(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x214);
}

// Slot +0x008
// @func 0x00326680
void sub_0326680(Unk_MenuDataSource* p, int value)
{
    at<int>(p, 0x214) = value;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x00326690
void sub_0326690(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x003266a0
void sub_03266a0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}

// Slot +0x038
// @func 0x003266b0
void sub_03266b0(Unk_MenuDataSource* p)
{
    at<int>(p, 0x214) = 0;
}

// Slot +0x050
// @func 0x003266c0
int sub_03266c0(Unk_MenuDataSource* p)
{
    return at<int>(p, 0x210) - 1;
}

// Slot +0x010 (D1, empty in the image)
// @func 0x003266d0
void sub_03266d0(Unk_MenuDataSource* p)
{
    return;
}

// Slot +0x018 (D0)
// @func 0x003266e0
void sub_03266e0(Unk_MenuDataSource* p)
{
    sub_0c81050(p);
}
