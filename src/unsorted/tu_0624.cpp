// Reconstruction of TU 624 (0x646f50..0x6471a3, 5 functions) by opus-night.
// No source-path string (TUs 623 and 625 have none either); its callers are the menu and
// task code (task.cpp TU 626, menuhost.cpp, menudatasource.cpp), so it is game code of unknown
// name next to game/tasks.
//
// Story / chapter queries on the task graph g_164a780: the first node of a story, the menu
// task node, the completion fraction of a story's subnodes, and a DC-value sum over a node's
// complete subnodes.
#include <stddef.h>
#include <stdint.h>

#include "unk/game-chapters.h"   // Unk_StoryId, GameTaskSubnodeCollection, TU 624 prototypes
#include "unk/game-net.h"        // g_15dee08
#include "unk/gamelib-tasks.h"   // Unk_TaskNode, sub_0834db0, sub_0834f10, sub_0832b60, ...
#include "unk/level.h"           // Unk_GameIface
#include "unk/save.h"            // g_1647ac4
#include "unk/script.h"          // sub_0bc4d50
#include "unk/startup.h"         // g_1524a70

// @func 0x00646f50
Unk_TaskNode* sub_0646f50(Unk_StoryId story)
{
    if (story.m_id == (StringId32)g_1647ac4.m_value)
        return sub_0834db0(g_164a780, 0x194ee0d9, 0x25f35019);
    return sub_0834db0(g_164a780, 0xa4576adb, 0x8bd6e756);
}

// @func 0x00646f90
Unk_TaskNode* sub_0646f90()
{
    Unk_TaskGraph* pGraph = sub_0834f10(g_164a780);
    bool b = g_1524a70.field_00->vf_20();
    if (!g_15dee08[0x32] && b)
        return sub_0832b60(pGraph, 0xf26a97ed, 0xed857351);
    return sub_0832b60(pGraph, 0xf26a97ed, 0xd006e7b5);
}

// @func 0x00646ff0
float sub_0646ff0(Unk_StoryId story)
{
    GameTaskSubnodeCollection coll;
    coll.m_id = (U32)-1;   // UNRESOLVED: only this field is set before sub_0837fb0 fills the rest
    Unk_StoryId id(story);   // a copy of the id (its own stack slot), passed by address
    sub_0837fb0(&coll, &id.m_id, true);
    if (coll.m_numTaskSubnodes == 0)
        return 0.0f;

    // Q14: done is declared before total; the order only decides which register is cleared first.
    I32 done = 0;
    I32 total = 0;
    for (U64 i = 0; i < coll.m_numTaskSubnodes; i++)
    {
        Unk_TaskNode* pNode = coll.m_subnodes[i];
        switch ((I32)sub_0836190(pNode))
        {
        case 0x1eab4e4d:
        case 0x6eadbff7:
        case 0x780a5ff0:
            continue;
        case 0x2a2379ae:
            if (story.m_id == (StringId32)g_1647ac4.m_value)
                continue;
            break;
        }
        total++;
        done += sub_0837ad0(pNode);
    }
    if (total == 0)
        return 0.0f;
    return (float)done / (float)total;
}

// @func 0x00647140
bool sub_0647140(void* a, U32 b, void* pUser)
{
    float* pSum = (float*)pUser;
    Unk_TaskNode* pNode = sub_0833650(a, b);
    if (pNode && sub_0837ad0(pNode) && pNode->m_pInfo->field_0c)
    {
        const U8* pRec = (const U8*)sub_0bc4d50(pNode->m_pInfo->field_0c,
                                                *(const U32*)((const U8*)g_1524a70.field_00 + 0x2f94), NULL);
        if (pRec)
            *pSum += *(const float*)(pRec + 0x24);   // UNRESOLVED: what the DC record is
    }
    return true;
}

// @func 0x006470f0
float sub_06470f0(Unk_TaskNode* pNode)
{
    float sum = 0.0f;
    Unk_TaskGraph* pGraph = sub_0834f10(g_164a780);
    sub_0832fb0(pGraph, pNode->m_pDef->m_id, pNode->m_kind, sub_0647140, &sum, true);
    return sum;
}
