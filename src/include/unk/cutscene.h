// Cutscene area declarations (shared/src/gamelib/cutscene/, TUs 748-754, 976, 752).
// NOT an original header.  Owner: o55-gcut-1 (first author, for nd-cutscene-loader.cpp, TU 976).
// Others may append; do not reorder existing declarations.
// Evidence tags: [V] read/written as described (address), [N] name from image text, [I] inferred.
#ifndef UNK_CUTSCENE_H
#define UNK_CUTSCENE_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // Process, U32, I32, StringId32

// ---- cutscene-util.cpp (TU 748) / cutscene-table.cpp (TU 754) ----
struct Unk_Cutscene;
Process*      sub_07553b0(uint32_t id);   // 0x7553b0 cutscene process by id [I]
Unk_Cutscene* sub_075cfb0(U32 id);        // 0x75cfb0 logged-in cutscene by id [I]

// ---- nd-cutscene-loader.cpp (TU 976) ----
// DC sequence information a loader is spawned with.  Only the offsets the loader reads. [V 0x959e60]
struct Unk_CutsceneSeqEntry         // 0x18 bytes [V stride]
{
    U8          pad_00[8];
    StringId32  m_id;               // +0x08 [V] cutscene id (sub_075cfb0)
    U8          pad_0c[0xc];
};
struct Unk_CutsceneSeqLevel         // 0x10 bytes [V stride]; read as an Unk_LevelNameId {m_string, m_id}
{
    const char* m_string;           // +0x00 [V 0x7a67b0]
    StringId32  m_id;               // +0x08 [V 0x7a67b0]
    U32         pad_0c;
};
struct Unk_CutsceneSeqInfo
{
    const char*            m_name;        // +0x00 [V] printed as 'Cutscene %s'; actor want-load name
    U32                    m_id;          // +0x08 [V] cutscene process id (sub_07553b0)
    U32                    pad_0c;
    U32                    m_numEntries;  // +0x10 [V]
    U32                    pad_14;
    Unk_CutsceneSeqEntry*  m_entries;     // +0x18 [V]
    U8                     pad_20[8];
    I32                    m_numLevels;   // +0x28 [V]
    U32                    pad_2c;
    Unk_CutsceneSeqLevel*  m_levels;      // +0x30 [V]
};
// Spawn info user data (Unk_ProcessSpawnInfo::field_28): 'NdCutsceneLoaderSpawnInfo expected!' [N]
struct NdCutsceneLoaderSpawnInfo
{
    const Unk_CutsceneSeqInfo* m_pSeq;   // +0x00 [V] 'No DC Sequence Information specified!'
    I32                        m_index;  // +0x08 [V] entry index, < 0 = all entries
    bool                       m_flag;   // +0x0c [V] forwarded with event 0xc02fc362 [I role]
};

extern Unk_TypeRecord g_16e2bc0;          // type record "NdCutsceneLoader" (parent "Process") [N]
Process* sub_0959d90(Process* p);         // 0x959d90 checked cast to NdCutsceneLoader [I]
const Process* sub_0959dd0(const Process* p);   // 0x959dd0 same, const [I]
const char* sub_095a1d0(const Process* p);      // 0x95a1d0 sequence name
uint32_t sub_095a2f0(Process* p);         // 0x95a2f0 sequence cutscene id

// ---- cutscene-capture.cpp (TU 752) ----
extern U8 g_1520560[];   // capture settings bytes: +4 enable gate (0x75a370), +5 double resolution (0x75a3a0) [V]

// cutscene-util.cpp (TU 748), same prototype as the definition; declared by o55-ndmisc-2 for
// frame-params.cpp (DisableGameFrame reads byte +0x13d of the result) [V 0x9b21cc].
void* sub_0755580();   // 0x755580

#endif // UNK_CUTSCENE_H
