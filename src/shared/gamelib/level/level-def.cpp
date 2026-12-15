// level-def.cpp
//
// TU 778, 7 functions, 0x7a3b20 .. 0x7a5050.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/level-def.cpp
//
// LevelDef [N] describes what a level needs: its packages, actor / cutscene packs,
// other level defs ("cache"), script modules, particle modules, sound banks and LUT
// tables.  It is read from the text file "<root>/<prefix>pak<N>/<name>.txt", one
// "<keyword> <value>" per line, and is used to prefetch the files and to load the
// script modules.
#include <stdio.h>
#include "unk/level.h"
#include "unk/msg.h"
#include "unk/ndlib-io.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/level-def.cpp";

// Members of the object at g_1524a70.field_00 and of g_1524a70 that this file reads but
// whose types are not reconstructed.  [V offsets; roles I]
static inline const U8* GameObj()      { return (const U8*)Unk_GetGameIface(); }
static inline bool  KeepTstrmPackages() { return GameObj()[0x2e21] != 0; }
static inline bool  HasOverrideRoot()   { return GameObj()[0x2e20] != 0; }
static inline const char* OverrideRoot(){ return (const char*)GameObj() + 0x1598; }
static inline const char* DataRoot()    { return (const char*)GameObj() + 0x1998; }
static inline const char* PakPrefix()   { return (const char*)GameObj() + 0x2e22; }
static inline U32 G1524(U32 off)        { return *(const U32*)((const U8*)&g_1524a70 + off); }
static inline Unk_Prefetcher* Prefetcher() { return *(Unk_Prefetcher* const*)((const U8*)&g_1524a70 + 0x30); }

// @func 0x007a3b20 sym=_ZN8LevelDefC2EPKc
LevelDef::LevelDef(const char* pName)
{
    m_pName = pName;
    m_nameId = StringToStringId(pName, true);
    m_flags = 0;
    pad_0d = 0;  // Included in the 16-byte clear at +0x0c.
    m_numPackages = 0;
    m_numActors = 0;
    m_numCaches = 0;
    m_numModules = 0;
    m_numSoundBanks = 0;
    m_numParticleModules = 0;
    m_numLutTables = 0;
    m_actorNames = NULL;
    m_actorIds = NULL;
    m_soundBanks = NULL;
    m_particleModules = NULL;
    m_lutTables = NULL;
    RECON_ASSERTF(strlen(pName) < 0x40, "strlen(pName) < Level::kMaxLevelNameLength", s_file, "LevelDef",
                  0x1f, "Level name '%s' is too long!", pName);
    for (int i = 0; i < 5; ++i)
        m_packages[i] = NULL;
}

static inline bool StartsWith(const char* s, const char* key)
{
    return strncmp(s, key, strlen(key)) == 0;
}

// @func 0x007a3bf0
// ReadTxtFile [N].  Parses the lines up to the end of the text or up to a
// "level-name" line, and returns the number of bytes consumed (with no "level-name"
// line the position is NULL and the result is -(int)pText, as compiled).  The lists
// are gathered on the stack and copied into arrays from the pushed allocator.
int ReadTxtFile(LevelDef* p, const char* pText, U64 unused, Unk_Allocator* pAlloc)
{
    (void)unused;
    if (pAlloc != NULL)
        PushAllocator(pAlloc, "", 0, "");

    char word[0x800];
    const char* lutTables[8];
    StringId32  particleModules[0x80];
    StringId32  modules[0x40];
    const char* soundBanks[0x100];
    const char* actorNames[0xa0];
    StringId32  actorIds[0xa0];
    const char* caches[0x81];

    const char* line = NULL;
    if (pText != NULL) {
        bool keepTstrm = KeepTstrmPackages();
        line = pText;
        for (;;) {
            if (*line == '\0' || StartsWith(line, "level-name"))
                break;
            if (StartsWith(line, "package")) {
                sscanf(line, "package %s", word);
                if (keepTstrm || strstr(word, "-tstrm") == NULL) {
                    int len = (int)strlen(word);
                    if (len > 6 && strcmp(word + len - 6, "ingame") == 0)
                        snprintf(word, 0x80, "%s%u", word, G1524(0xbc));
                    // A "main/pak" prefix (plus three more characters) is dropped.
                    const char* name = StartsWith(word, "main/pak") ? word + 11 : word;
                    p->m_packages[p->m_numPackages] = Unk_GetNameCache()->Cache(name);
                    p->m_numPackages++;
                }
            } else if (StartsWith(line, "actor")) {
                sscanf(line, "actor %s", word);
                I16 n = p->m_numActors;
                actorNames[n] = Unk_GetNameCache()->Cache(word);
                actorIds[n] = StringToStringId(word, true);
                p->m_numActors++;
            } else if (StartsWith(line, "cutscene")) {
                sscanf(line, "cutscene %s", word);
                I16 n = p->m_numActors;
                actorNames[n] = Unk_GetNameCache()->Cache(word);
                actorIds[n] = StringToStringId(word, true);
                p->m_numActors++;
            } else if (StartsWith(line, "cache")) {
                sscanf(line, "cache %s", word);
                caches[p->m_numCaches] = Unk_GetNameCache()->Cache(word);
                p->m_numCaches++;
            } else if (StartsWith(line, "symbol")) {
                sscanf(line, "symbol %s", word);
                const Unk_ScriptModuleInfo* pInfo = sub_0bbed80(StringToStringId(word, true), false);
                if (pInfo != NULL) {
                    // the module id of the module that defines the symbol (info +0x18)
                    modules[p->m_numModules] = *(const U32*)((const U8*)pInfo + 0x18);
                    p->m_numModules++;
                }
            } else if (StartsWith(line, "module")) {
                sscanf(line, "module %s", word);
                modules[p->m_numModules] = StringToStringId(word, true);
                p->m_numModules++;
            } else if (StartsWith(line, "particle-module")) {
                sscanf(line, "particle-module %s", word);
                particleModules[p->m_numParticleModules] = StringToStringId(word, true);
                p->m_numParticleModules++;
            } else if (StartsWith(line, "sound-bank")) {
                sscanf(line, "sound-bank %s", word);
                soundBanks[p->m_numSoundBanks] = Unk_GetNameCache()->Cache(word);
                p->m_numSoundBanks++;
            } else if (StartsWith(line, "lut-table")) {
                sscanf(line, "lut-table %s", word);
                lutTables[p->m_numLutTables] = Unk_GetNameCache()->Cache(word);
                p->m_numLutTables++;
            }
            line = strchr(line + 1, '\n');
            if (line == NULL)
                break;
            ++line;
        }
    }

    if (p->m_numCaches != 0) {
        p->m_caches = (const char**)sub_0c810b0(p->m_numCaches * sizeof(const char*), 4);
        memcpy(p->m_caches, caches, p->m_numCaches * sizeof(const char*));
    }
    if (p->m_numActors != 0) {
        p->m_actorNames = (const char**)sub_0c810b0(p->m_numActors * sizeof(const char*), 4);
        p->m_actorIds = (StringId32*)sub_0c810b0(p->m_numActors * sizeof(StringId32), 4);
        memcpy(p->m_actorNames, actorNames, p->m_numActors * sizeof(const char*));
        memcpy(p->m_actorIds, actorIds, p->m_numActors * sizeof(StringId32));
    }
    if (p->m_numSoundBanks != 0) {
        p->m_soundBanks = (const char**)sub_0c810b0(p->m_numSoundBanks * sizeof(const char*), 4);
        memcpy(p->m_soundBanks, soundBanks, p->m_numSoundBanks * sizeof(const char*));
    }
    if (p->m_numModules != 0) {
        p->m_modules = (StringId32*)sub_0c810b0(p->m_numModules * sizeof(StringId32), 4);
        memcpy(p->m_modules, modules, p->m_numModules * sizeof(StringId32));
    }
    if (p->m_numParticleModules != 0) {
        p->m_particleModules = (StringId32*)sub_0c810b0(p->m_numParticleModules * sizeof(StringId32), 4);
        memcpy(p->m_particleModules, particleModules, p->m_numParticleModules * sizeof(StringId32));
    }
    if (p->m_numLutTables != 0) {
        p->m_lutTables = (const char**)sub_0c810b0(p->m_numLutTables * sizeof(const char*), 4);
        memcpy(p->m_lutTables, lutTables, p->m_numLutTables * sizeof(const char*));
    }

    // The checks run after the stack arrays were filled (overflows happen first).
    RECON_ASSERTF(p->m_numPackages <= 5, "m_numPackages <= Level::kMaxPackagesPerLevel", s_file,
                  "ReadTxtFile", 199, "Level %s references too many packages (%i). Maximum is %i.\n",
                  p->m_pName, (int)p->m_numPackages, 5);
    RECON_ASSERTF(p->m_numActors <= 0xa0, "m_numActors <= Level::kMaxActorsPerLevel", s_file, "ReadTxtFile",
                  0xc9, "Level %s references too many actor packs (%i). Maximum is %i.\n", p->m_pName,
                  (int)p->m_numActors, 0xa0);
    RECON_ASSERTF(p->m_numSoundBanks <= 0x100, "m_numSoundBanks <= Level::kMaxSoundBanksPerLevel", s_file,
                  "ReadTxtFile", 0xcb, "Level %s references too many sound banks (%i). Maximum is %i.\n",
                  p->m_pName, (int)p->m_numSoundBanks, 0x100);
    RECON_ASSERT(p->m_numCaches <= 0x80, "m_numCaches <= Level::kMaxCachePerLevel", s_file, "ReadTxtFile", 0xcc);
    RECON_ASSERT(p->m_numModules <= 0x40, "m_numModules <= Level::kMaxModulesPerLevel", s_file, "ReadTxtFile",
                 0xcd);
    RECON_ASSERT(p->m_numParticleModules <= 0x80, "m_numParticleModules <= Level::kMaxPartModulesPerLevel",
                 s_file, "ReadTxtFile", 0xce);
    RECON_ASSERT(p->m_numLutTables <= 8, "m_numLutTables <= Level::kMaxLutTablesPerLevel", s_file,
                 "ReadTxtFile", 0xcf);

    if (pAlloc != NULL)
        PopAllocator();
    p->m_flags |= 1;
    return (int)((intptr_t)line - (intptr_t)pText);
}

// @func 0x007a49f0
// LoadTxtFile [N].  Opens "<root>/<prefix>pak<N>/<name>.txt" (override root first when
// enabled, then the data root), reads it whole into temp memory and parses it.  False
// when neither file opens.
bool LoadTxtFile(LevelDef* p, Unk_Allocator* pAlloc)
{
    bool pushed = pAlloc != NULL;
    if (pushed)
        PushAllocator(pAlloc, "", 0, "");

    char path[0x204];
    int32_t fh = 0;
    int res = 0;
    bool opened = false;
    if (HasOverrideRoot()) {
        sprintf(path, "%s/%spak%d/%s.txt", OverrideRoot(), PakPrefix(), G1524(0xb8), p->m_pName);
        res = g_1524a70.field_28->sub_0a489b0(path, &fh, 0, false);
        opened = fh != 0;
    }
    if (!opened) {
        sprintf(path, "%s/%spak%d/%s.txt", DataRoot(), PakPrefix(), G1524(0xb8), p->m_pName);
        res = g_1524a70.field_28->sub_0a489b0(path, &fh, 0, false);
        if (fh == 0) {
            if (pushed)
                PopAllocator();
            return false;
        }
    }
    RECON_ASSERT(res <= 0, "!openRes.Failed()", s_file, "LoadTxtFile", 0xfe);

    Unk_FileStat st;
    memset(&st, 0, sizeof(st));
    res = g_1524a70.field_28->sub_0a48b00(fh, &st);
    if (res < 1) {
        ScopedTempAllocator temp("", 0, "");
        char* pText = (char*)sub_0c810b0(st.field_00 + 1, 0x10);
        int64_t read;
        g_1524a70.field_28->sub_0a48c00(fh, pText, st.field_00, &read, 0, false);
        pText[read] = '\0';
        g_1524a70.field_28->sub_0a48ab0(fh);
        ReadTxtFile(p, pText, 0, pAlloc);
    } else {
        RECON_ASSERT_FAIL("!statRes.Failed()", s_file, "LoadTxtFile", "", 0x105);
    }
    if (pushed)
        PopAllocator();
    return true;
}

// @func 0x007a4c60
// Requests the script modules: synchronous load (sub_0bbdd90) for modules already
// known to a collection, else an asynchronous request; allocator context 0x12.
void sub_07a4c60(const LevelDef* p)
{
    for (I64 i = 0; i < p->m_numModules; ++i) {
        U32 id = p->m_modules[i];
        if (sub_0bbef90(id)) {
            Unk_AllocContext ctx = { 0x12 };
            sub_0bbdd90(id, &ctx);
        } else {
            Unk_AllocContext ctx = { 0x12 };
            sub_0bbe000(id, &ctx);
        }
    }
}

// @func 0x007a4cf0
// Releases the script modules (no wait).
void sub_07a4cf0(const LevelDef* p)
{
    for (I64 i = 0; i < p->m_numModules; ++i)
        sub_0bbe3d0(p->m_modules[i], false);
}

// @func 0x007a4d30
// True when every script module is loaded.
bool sub_07a4d30(const LevelDef* p)
{
    for (I64 i = 0; i < p->m_numModules; ++i)
        if (!sub_0bbe9d0(p->m_modules[i]))
            return false;
    return true;
}

// @func 0x007a4d80
// Prefetches the level's files: package and actor .pak files (each also as
// "-tstrm"), and the sound banks.  With `recurse`, the cached level defs too (one
// level deep).  The prefetcher is g_1524a70+0x30 (UNRESOLVED member).
void sub_07a4d80(const LevelDef* p, int priority, bool recurse)
{
    Unk_Prefetcher* pf = Prefetcher();
    char buf[0x100];
    buf[0] = '\0';
    for (I64 i = 0; i < p->m_numPackages; ++i) {
        PrefetchFile(pf, sub_03e7420(buf, "%s/%spak%i/%s.pak", DataRoot(), PakPrefix(), G1524(0xb8),
                                     p->m_packages[i]), priority, 0, true);
        PrefetchFile(pf, sub_03e7420(buf, "%s/%spak%i/%s-tstrm.pak", DataRoot(), PakPrefix(), G1524(0xb8),
                                     p->m_packages[i]), priority, 0, true);
    }
    for (I64 i = 0; i < p->m_numActors; ++i) {
        PrefetchFile(pf, sub_03e7420(buf, "%s/%sactor%i/%s.pak", DataRoot(), PakPrefix(), G1524(0xb0),
                                     p->m_actorNames[i]), priority, 0, true);
        PrefetchFile(pf, sub_03e7420(buf, "%s/%sactor%i/%s-tstrm.pak", DataRoot(), PakPrefix(), G1524(0xb0),
                                     p->m_actorNames[i]), priority, 0, true);
    }
    if (p->m_soundBanks != NULL) {
        for (I64 i = 0; i < p->m_numSoundBanks; ++i)
            PrefetchFile(pf, sub_03e7420(buf, "%s/sound1/banks/%s.bnk", DataRoot(), p->m_soundBanks[i]),
                         priority, 0, true);
    }
    if (recurse) {
        for (I64 i = 0; i < p->m_numCaches; ++i) {
            const LevelDef* pDef = sub_079f820(Unk_GetLevelMgr(), StringToStringId(p->m_caches[i], true));
            if (pDef != NULL)
                sub_07a4d80(pDef, priority, false);
        }
    }
}
