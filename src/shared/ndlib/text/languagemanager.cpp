// TU 1382: c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/text/languagemanager.cpp
//
// The language manager: a fixed table of 21 language descriptors (0x40 bytes each),
// four per-category lists of selectable languages and the current language per
// category.  Selecting a language reloads the text tables of TU 1379.  The single
// instance is the global g_1a89630 (85 code references outside this TU).
// Class and method names are not evidenced except FindPlayGoAvailableLanguage
// (own assert __FUNCTION__); the type is Unk_LanguageManager.
//
// Also here: integer / float formatting with localised separators (text ids
// 0x43511ad3 thousands separator, 0xaaa1ef9b decimal point; INFERRED roles).

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/text.h"

// @func 0x00be8960 sym=_ZL11sub_0be8960PcmPKcz
// @func 0x00be8a20 sym=_ZL11sub_0be8a20PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0be8960, sub_0be8a20)

// ---------------------------------------------------------------------------
// External pieces used by this TU (declared locally: owned by other TUs).
// TU 1379 text databases (g_1a89460 "common", g_1a892c0 "networking",
// g_1a89390 "subtitles-temp", g_1a893f8 "subtitles") are declared in unk/text.h.
// ---------------------------------------------------------------------------
bool sub_078dba0(const char *chunkName);                       // INFERRED: PlayGo chunk/label available
struct Unk_1743038;
extern Unk_1743038 g_1743038;
bool sub_0a48010(Unk_1743038 *fs, const char *path);           // INFERRED: file exists

struct Unk_181dc20
{
    uint8_t pad_000[0x140];
    int32_t field_140;   // +0x140 set to 1 when the voice language differs  [V]
};
extern Unk_181dc20 g_181dc20;



static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/text/languagemanager.cpp";

// @func 0x00be9a60
Unk_LanguageInfo::Unk_LanguageInfo(uint32_t id, uint32_t nameId, const char *ptr28,
                                   uint32_t field10, const char *speechName,
                                   const char *name, const char *ptr20, uint32_t field08,
                                   uint32_t sceLanguage, bool available)
{
    m_id = id;
    m_nameId = nameId;
    field_28 = ptr28;
    field_10 = field10;
    m_available = available;
    field_20 = ptr20;
    m_speechName = speechName;
    m_name = name;
    field_08 = field08;
    m_sceLanguage = sceLanguage;
}

// @func 0x00be9ab0
// True when either the "<speech>-sp" or "<speech>-mp" PlayGo chunk is available.
// Uses the global instance, not `this` (verified: lea 0x1a89630).
bool Unk_LanguageManager::sub_0be9ab0(uint32_t lang)
{
    char sp[32];
    char mp[32];
    sprintf(sp, "%s-sp", g_1a89630.m_languages[lang].m_speechName);
    sprintf(mp, "%s-mp", g_1a89630.m_languages[lang].m_speechName);
    return sub_078dba0(sp) || sub_078dba0(mp);
}

// @func 0x00be9b20
uint32_t Unk_LanguageManager::FindPlayGoAvailableLanguage(uint32_t lang)
{
    if (sub_0be9ab0(lang))
        return lang;
    if (sub_0be9ab0(0))
        return 0;
    for (int i = 0; i < kNumLanguages; ++i) {
        if (sub_0be9ab0(i))
            return i;
    }
    RECON_ASSERTF(false, "false", kFile, "FindPlayGoAvailableLanguage", 0x127,
                  "No languages are available!");
    return lang;
}

// @func 0x00bea100
// Position of `lang` in category list `category`, or -1.
int Unk_LanguageManager::sub_0bea100(uint32_t category, uint32_t lang)
{
    const Unk_LanguageList &list = m_lists[category];
    for (int64_t i = 0; i < list.m_count; ++i) {
        if (m_languages[list.m_indices[i]].m_id == lang)
            return (int)i;
    }
    return -1;
}

// @func 0x00be9f40
// Selects `lang` for `category` (0 = all text, 1 and 3 = subsets, 2 = voice;
// INFERRED meanings) and reloads the affected text tables.
bool Unk_LanguageManager::sub_0be9f40(uint32_t category, uint32_t lang)
{
    if (sub_0bea100(category, lang) < 0)
        return false;
    if (!m_languages[lang].m_available)
        return false;
    if (category == 0) {
        m_current[0] = lang;
        m_current[1] = lang;
        m_current[3] = lang;
        m_current[2] = m_languages[lang].field_10;
        sub_0be44b0(&g_1a89460);
        sub_0be4c00(&g_1a89460, lang);
        sub_0be4c00(&g_1a893f8, lang);
        sub_0be4c00(&g_1a89390, lang);
        sub_0be4c00(&g_1a892c0, lang);
        return true;
    }
    m_current[category] = lang;
    sub_0be44b0(&g_1a89460);
    if (category == 3) {
        sub_0be4c40(&g_1a89460);
        sub_0be4c40(&g_1a892c0);
        sub_0be4c00(&g_1a893f8, lang);
    } else if (category == 1) {
        sub_0be4c00(&g_1a89460, lang);
        sub_0be4c00(&g_1a892c0, lang);
        sub_0be4c40(&g_1a893f8);
    }
    return true;
}

// @func 0x00be9cc0
// Called once from GameInitInternal.  Builds the table, picks the first available
// language (overridden by the one matching the system language), then a voice
// language that PlayGo can provide.
void Unk_LanguageManager::sub_0be9cc0(Unk_LanguageSettings *settings)
{
    m_pSettings = settings;
    sub_0be8b40();

    uint32_t lang = 0;
    for (int i = 0; i < kNumLanguages; ++i) {
        if (m_languages[i].m_available) {
            lang = i;
            break;
        }
    }
    for (int i = 0; i < kNumLanguages; ++i) {
        if (m_languages[i].m_available &&
            m_languages[i].m_sceLanguage == m_pSettings->m_systemLanguage) {
            lang = i;
            break;
        }
    }

    uint32_t voice = FindPlayGoAvailableLanguage(m_languages[lang].field_10);
    if (voice == lang) {
        sub_0be9f40(0, lang);
        return;
    }
    g_181dc20.field_140 = 1;
    sub_0be9f40(0, lang);
    sub_0be9f40(2, voice);
}

// @func 0x00bea0c0
// Reloads all text tables for the current languages.
void Unk_LanguageManager::sub_0bea0c0()
{
    sub_0be44b0(&g_1a89460);
    sub_0be4c40(&g_1a892c0);
    sub_0be4c40(&g_1a89460);
    sub_0be4c40(&g_1a893f8);
}

// @func 0x00bea150
// Id of the language whose SCE language code equals the system language, or -1
// (availability not checked).
int Unk_LanguageManager::sub_0bea150()
{
    for (int i = 0; i < kNumLanguages; ++i) {
        if (m_languages[i].m_sceLanguage == m_pSettings->m_systemLanguage)
            return m_languages[i].m_id;
    }
    return -1;
}

// @func 0x00bea2a0
// True if language 18 or 19 is available.  UNRESOLVED: which languages these are.
bool Unk_LanguageManager::sub_0bea2a0()
{
    return m_languages[18].m_available || m_languages[19].m_available;
}

// @func 0x00bea2c0
// True when both speech archives of `lang` exist.  No callers.
bool Unk_LanguageManager::sub_0bea2c0(uint32_t lang)
{
    char root[128];
    char path[256];
    memcpy(root, m_pSettings->m_rootPath, strlen(m_pSettings->m_rootPath) + 1);
    sprintf(path, "%s/build/main/sound1/streams/speech/%s-mp.psarc", root,
            m_languages[lang].m_speechName);
    bool result = false;
    if (sub_0a48010(&g_1743038, path)) {
        sprintf(path, "%s/build/main/sound1/streams/speech/%s-sp.psarc", root,
                m_languages[lang].m_speechName);
        result = sub_0a48010(&g_1743038, path);
    }
    return result;
}

// @func 0x00bea390
// Formats an integer with the localised thousands separator (groups of three,
// up to 10^12); values up to 9999 are printed plainly.  Always terminates.
void sub_0bea390(char *buf, int size, int value)
{
    if (value > 9999) {
        int ones = value % 1000;
        int thousands = (value / 1000) % 1000;
        int millions = (value / 1000000) % 1000;
        int billions = (value / 1000000000) % 1000;
        const char *sep = sub_0be50f0(&g_1a89460, 0x43511ad3);
        if (billions)
            snprintf(buf, size, "%i%s%03i%s%03i%s%03i", billions, sep, millions, sep, thousands,
                     sep, ones);
        else if (millions)
            snprintf(buf, size, "%i%s%03i%s%03i", millions, sep, thousands, sep, ones);
        else if (thousands)
            snprintf(buf, size, "%i%s%03i", thousands, sep, ones);
        else
            snprintf(buf, size, "%i", ones);
    } else {
        snprintf(buf, size, "%i", value);
    }
    buf[size - 1] = 0;
}

// @func 0x00bea530
// Same grouping (without the 9999 shortcut), then substituted into text 0x4fc6dc93.
void sub_0bea530(char *out, int size, int value)
{
    char number[64];
    int ones = value % 1000;
    int thousands = (value / 1000) % 1000;
    int millions = (value / 1000000) % 1000;
    int billions = (value / 1000000000) % 1000;
    const char *sep = sub_0be50f0(&g_1a89460, 0x43511ad3);
    if (billions)
        snprintf(number, sizeof(number), "%i%s%03i%s%03i%s%03i", billions, sep, millions, sep,
                 thousands, sep, ones);
    else if (millions)
        snprintf(number, sizeof(number), "%i%s%03i%s%03i", millions, sep, thousands, sep, ones);
    else if (thousands)
        snprintf(number, sizeof(number), "%i%s%03i", thousands, sep, ones);
    else
        snprintf(number, sizeof(number), "%i", ones);
    sub_0be51e0(&g_1a89460, out, size, 0x4fc6dc93, number, NULL, NULL);
    out[size - 1] = 0;
}

// @func 0x00bea700
// Formats a float with `decimals` fractional digits and the localised decimal point.
// The fraction is scaled by 10 per digit and truncated (no rounding).
void sub_0bea700(char *buf, int size, float value, int decimals)
{
    float a = value < 0.0f ? -value : value;
    uint32_t whole = (uint32_t)(int64_t)a;
    float frac = a - (float)whole;
    for (int i = decimals; i != 0; --i)
        frac *= 10.0f;
    const char *sign = value < 0.0f ? "-" : "";
    const char *point = sub_0be50f0(&g_1a89460, 0xaaa1ef9b);
    snprintf(buf, size, "%s%u%s%0*u", sign, whole, point, decimals, (uint32_t)(int64_t)frac);
}

// @func 0x00bea7c0
// Float variant substituted into text 0xa2397aab.
void sub_0bea7c0(char *out, int size, float value, int decimals)
{
    float a = value < 0.0f ? -value : value;
    uint32_t whole = (uint32_t)(int64_t)a;
    float frac = a - (float)whole;
    for (int i = decimals; i != 0; --i)
        frac *= 10.0f;
    const char *sign = value < 0.0f ? "-" : "";
    const char *point = sub_0be50f0(&g_1a89460, 0xaaa1ef9b);
    char number[32];
    snprintf(number, sizeof(number), "%s%u%s%0*u", sign, whole, point, decimals,
             (uint32_t)(int64_t)frac);
    number[sizeof(number) - 1] = 0;
    sub_0be51e0(&g_1a89460, out, size, 0xa2397aab, number, NULL, NULL);
}
