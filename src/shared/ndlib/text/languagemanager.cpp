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
#include "unk/ndlib-io.h"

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
    // Q14: tests written in the reverse of the original's compare order (3 first), the order
    // 3.8.1 reverses back; the two cases are exclusive.
    if (category == 1) {
        sub_0be4c00(&g_1a89460, lang);
        sub_0be4c00(&g_1a892c0, lang);
        sub_0be4c40(&g_1a893f8);
    } else if (category == 3) {
        sub_0be4c40(&g_1a89460);
        sub_0be4c40(&g_1a892c0);
        sub_0be4c00(&g_1a893f8, lang);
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
    if (g_1743038.sub_0a48010(path)) {
        sprintf(path, "%s/build/main/sound1/streams/speech/%s-sp.psarc", root,
                m_languages[lang].m_speechName);
        result = g_1743038.sub_0a48010(path);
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

#include "unk/level.h"
struct Unk_ProductConfig* sub_09b0ec0(Unk_GameIface*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");


// @func 0x00be8b40
void Unk_LanguageManager::sub_0be8b40()
{
    auto product=[&]() { return (uint8_t*)sub_09b0ec0((Unk_GameIface*)m_pSettings); };
    auto& mask=m_pSettings->field_2ed4;
    mask=*(uint32_t*)(product()+0x1b0);
    bool englishOnly=((Unk_GameIface*)m_pSettings)->vf_20();
    bool uk=*(uint32_t*)(product()+0x1b4)==2;

    // Descriptor values from the inlined constructors. A zero speech
    // index maps to English even when the interface is localized.
    struct Language {
        uint32_t nameId,index,system,speech;
        const char* code;
        const char* upper;
        const char* name;
    };
    static const Language table[kNumLanguages]={
        {0x93da30bb, 2, 1, 0,"eng","ENGLISH","english"},
        {0x83fcc51a, 3, 2, 1,"fre","FRENCH","french"},
        {0x98e5499e, 4, 5, 2,"ita","ITALIAN","italian"},
        {0xb36e1886, 5, 4, 3,"ger","GERMAN","german"},
        {0xe99f4001, 6, 3, 4,"spa","SPANISH","spanish"},
        {0x61ae8f93, 8,14, 0,"dan","DANISH","danish"},
        {0x444fd5b4, 9, 7, 6,"por","PORTUGUESE","portuguese"},
        {0x50fff313,10, 6, 0,"dut","DUTCH","dutch"},
        {0x2af9444e,11, 0, 8,"jpn","JAPANESE","japanese"},
        {0xdbb8ea82,12, 9, 0,"kor","KOREAN","korean"},
        {0xb705e2b2,13,12, 0,"fin","FINNISH","finnish"},
        {0x8b0c1d9d,14,15, 0,"nor","NORWEGIAN","norwegian"},
        {0xcd435139,15,13, 0,"swe","SWEDISH","swedish"},
        {0x196f41cb,16,10, 0,"chi","CHINESE","chinese"},
        {0xc4cbfa2b,17, 8,14,"rus","RUSSIAN","russian"},
        {0xf4521302,18,16,15,"pol","POLISH","polish"},
        {0x9bcd17cc,19,20,16,"sas","SAM_SPANISH","sam-spanish"},
        {0xe97feb0f,20,17,17,"bra","BRAZILIAN","brazilian"},
        {0x63ad5867,21, 1, 0,"gre","GREEK","greek"},
        {0x5226da91,22, 1, 0,"cze","CZECH","czech"},
        {0x8e2f0d70,23,19, 0,"tur","TURKISH","turkish"},
    };
    for (unsigned i=0;i<kNumLanguages;++i) {
        const Language& d=table[i];
        unsigned voice=englishOnly ? 0 : d.speech;
        m_languages[i]=Unk_LanguageInfo(i,d.nameId,d.upper,voice,table[voice].name,
                                       !i && uk ? "ukenglish" : d.name,d.code,
                                       !i && uk ? 7 : d.index,d.system,(mask&(1u<<i))!=0);
    }
    unsigned system=m_pSettings->m_systemLanguage;
    if (system!=9) m_languages[9].m_available=false;
    if ((system&~1u)!=10) m_languages[13].m_available=false;
    if (((uint8_t*)m_pSettings)[0x2e3d] && (product()[0x1cc]&4)) {
        char root[128],path[256];
        strcpy(root,m_pSettings->m_rootPath);
        if (product()[0x1cc]&4) strcpy(root,(const char*)product()+0xa4);
        for (unsigned i=0;i<kNumLanguages;++i) {
            auto& desc=g_1a89630.m_languages[i];
            bool available=(mask&(1u<<i))!=0;
            if (available && desc.field_10) {
                sprintf(path,"%s/build/main/sound1/streams/speech/%s-mp.psarc",root,desc.m_speechName);
                available=g_1743038.sub_0a48010(path);
                if (!available) mask&=~(1u<<i);
            }
            m_languages[i].m_available=available;
        }
    }
    for (auto& list:m_lists) {
        list.m_count=0;
        for (unsigned i=0;i<kNumLanguages;++i)
            if (m_languages[i].m_available) list.m_indices[list.m_count++]=i;
    }
    auto& speech=m_lists[2];
    speech.m_count=1;
    if (!g_1524a70.field_00->vf_20()) {
        const unsigned localized[]={1,2,3,4,6,8,14,15,16,17};
        for (unsigned i:localized)
            if (m_languages[i].m_available) speech.m_indices[speech.m_count++]=i;
    }
}
