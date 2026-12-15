// shared/src/gamelib/save/savegui.cpp (TU 840, 0x810b10..0x811899, 10 functions).
// Reconstruction by o55-gsave-1.  Path from the assert strings.
//
// Thin wrappers around the system save-data dialog: initialise/terminate it once, and
// open it in each of its modes (list, user message, system message, error code, progress
// bar).  Every Open* builds a 0x98-byte parameter block plus the sub-blocks its mode needs
// on the stack and asserts that sceSaveDataDialogOpen returns SCE_OK, formatting the error
// code with sub_080c170.  Callers are the two state-machine updates in TU 990.
//
// Names with image evidence: OpenDialogList, OpenDialogConfirm (two overloads),
// OpenDialogProgressBar, OpenDialogError, OpenDialogSystemMessage, OpenDialogUserMessage
// (assert function names).  The SCE functions are NID-resolved imports.  The three
// init/term/query helpers and all parameter roles are placeholders/INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/text.h"          // sub_0be50f0, g_1a89460 ("common" text db)
#include "unk/sce-savedata.h"
#include "unk/save.h"          // sub_080c170

#define SAVEGUI_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/save/savegui.cpp"

#define SCE_OK 0
// Second accepted result of sceSaveDataDialogInitialize.  INFERRED: "already initialised".
#define SAVEGUI_ERROR_ALREADY_INITIALIZED ((int)0x80b80002)

// Text id of the new-item label (SID; string UNRESOLVED).
static const uint32_t kNewItemTextId = 0xe9610985u;

static volatile uint8_t g_1647b90;   // .bss 0x1647b90: dialog system initialised (accessed rip-relative: static)

// Fills the optional "new item" block.  INFERRED helper boundary (the code is identical at
// every site).
#define FILL_NEW_ITEM(item, iconBuf, iconSize)                     \
    do {                                                           \
        (item).field_00 = sub_0be50f0(&g_1a89460, kNewItemTextId); \
        (item).field_08 = (iconBuf);                               \
        (item).field_10 = (iconSize);                              \
    } while (0)

#define CHECK_OPEN(ret, func, line)                                                     \
    RECON_ASSERTF((ret) == SCE_OK, "ret == SCE_OK", SAVEGUI_FILE, func, line,           \
                  "sceSaveDataDialogOpen() returned %s", sub_080c170(ret))

// @func 0x00810b10
// Returns 0 when the dialog system is (or already was) initialised, else the error.
int sub_0810b10()
{
    if (g_1647b90 & 1)
        return 0;
    int ret = sceSaveDataDialogInitialize();
    if (ret != SCE_OK && ret != SAVEGUI_ERROR_ALREADY_INITIALIZED)
        return ret;
    g_1647b90 = true;
    return 0;
}

// @func 0x00810b40
void sub_0810b40()
{
    if (g_1647b90 & 1) {
        sceSaveDataDialogTerminate();
        g_1647b90 = false;
    }
}

// @func 0x00810b70
// No callers in the image.
bool sub_0810b70()
{
    return (g_1647b90 & 1) != 0;
}

// @func 0x00810b80
void OpenDialogList(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirNames,
                    uint32_t dirNameCount, void* iconBuf, size_t iconSize)
{
    Unk_SaveDataDialogParam param;
    Unk_SaveDataDialogParamInit(&param);

    Unk_SaveDataDialogAnimParam anim;
    __builtin_memset(&anim, 0, sizeof(anim));
    anim.field_00 = 1;
    anim.field_04 = 0;

    param.field_34 = 1;
    param.field_38 = dispType;
    param.field_40 = &anim;

    Unk_SaveDataDialogNewItem newItem;
    __builtin_memset(&newItem, 0, sizeof(newItem));
    Unk_SaveDataDialogNewItem* pNewItem = NULL;
    if (iconBuf) {
        FILL_NEW_ITEM(newItem, iconBuf, iconSize);
        pNewItem = &newItem;
    }

    Unk_SaveDataDialogItems items;
    __builtin_memset(&items, 0, sizeof(items));
    items.field_00 = userId;
    items.field_08 = NULL;
    items.field_10 = dirNames;
    items.field_18 = dirNameCount;
    items.field_20 = pNewItem;
    items.field_28 = 5;
    items.field_38 = 0;

    param.field_48 = &items;

    int ret = sceSaveDataDialogOpen(&param);
    CHECK_OPEN(ret, "OpenDialogList", 0x61);
}

// @func 0x00810d60 sym=_Z17OpenDialogConfirmjiPK19Unk_SaveDataDirNamej
// System-message form (mode 3).
void OpenDialogConfirm(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                       uint32_t sysMsgType)
{
    Unk_SaveDataDialogParam param;
    Unk_SaveDataDialogParamInit(&param);

    Unk_SaveDataDialogAnimParam anim;
    Unk_SaveDataDialogItems items;
    __builtin_memset(&items, 0, sizeof(items));
    items.field_00 = userId;
    items.field_08 = NULL;
    items.field_10 = dirName;
    items.field_18 = dirName != NULL;

    Unk_SaveDataDialogSysMsgParam sysMsg;
    __builtin_memset(&sysMsg, 0, sizeof(sysMsg));
    sysMsg.field_00 = sysMsgType;

    __builtin_memset(&anim, 0, sizeof(anim));
    anim.field_00 = 1;
    anim.field_04 = 0;

    param.field_34 = 3;
    param.field_38 = dispType;
    param.field_40 = &anim;
    param.field_48 = &items;
    param.field_58 = &sysMsg;

    int ret = sceSaveDataDialogOpen(&param);
    CHECK_OPEN(ret, "OpenDialogConfirm", 0x84);
}

// @func 0x00810f00 sym=_Z17OpenDialogConfirmjiPK19Unk_SaveDataDirNamePKc
// User-message form (mode 2).  No callers in the image.
void OpenDialogConfirm(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                       const char* message)
{
    Unk_SaveDataDialogParam param;
    Unk_SaveDataDialogParamInit(&param);

    Unk_SaveDataDialogAnimParam anim;
    Unk_SaveDataDialogItems items;
    __builtin_memset(&items, 0, sizeof(items));
    items.field_00 = userId;
    items.field_08 = NULL;
    items.field_10 = dirName;
    items.field_18 = dirName != NULL;

    Unk_SaveDataDialogUserMsgParam userMsg;
    __builtin_memset(&userMsg, 0, sizeof(userMsg));
    userMsg.field_00 = 1;
    userMsg.field_08 = message;

    __builtin_memset(&anim, 0, sizeof(anim));
    anim.field_00 = 1;
    anim.field_04 = 0;

    param.field_34 = 2;
    param.field_38 = dispType;
    param.field_40 = &anim;
    param.field_48 = &items;
    param.field_50 = &userMsg;

    int ret = sceSaveDataDialogOpen(&param);
    CHECK_OPEN(ret, "OpenDialogConfirm", 0xa8);
}

// @func 0x008110a0
void OpenDialogProgressBar(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                           void* iconBuf, size_t iconSize)
{
    Unk_SaveDataDialogParam param;
    Unk_SaveDataDialogParamInit(&param);
    param.field_34 = 5;
    param.field_38 = dispType;

    Unk_SaveDataDialogNewItem newItem;
    __builtin_memset(&newItem, 0, sizeof(newItem));
    Unk_SaveDataDialogNewItem* pNewItem = NULL;
    if (iconBuf) {
        FILL_NEW_ITEM(newItem, iconBuf, iconSize);
        pNewItem = &newItem;
    }

    Unk_SaveDataDialogItems items;
    __builtin_memset(&items, 0, sizeof(items));
    items.field_00 = userId;
    items.field_08 = NULL;
    items.field_10 = dirName;
    items.field_18 = dirName != NULL;
    items.field_20 = pNewItem;
    items.field_28 = 0;
    items.field_30 = NULL;
    items.field_38 = 0;

    Unk_SaveDataDialogProgressParam progress;
    __builtin_memset(&progress, 0, sizeof(progress));
    progress.field_10 = 1;

    param.field_48 = &items;
    param.field_68 = &progress;

    int ret = sceSaveDataDialogOpen(&param);
    CHECK_OPEN(ret, "OpenDialogProgressBar", 0xda);
}

// @func 0x00811290
void OpenDialogError(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                     int32_t errorCode, void* iconBuf, size_t iconSize)
{
    Unk_SaveDataDialogParam param;
    Unk_SaveDataDialogParamInit(&param);

    Unk_SaveDataDialogAnimParam anim;
    __builtin_memset(&anim, 0, sizeof(anim));

    param.field_34 = 4;
    param.field_38 = dispType;
    param.field_40 = &anim;

    Unk_SaveDataDialogNewItem newItem;
    __builtin_memset(&newItem, 0, sizeof(newItem));
    Unk_SaveDataDialogNewItem* pNewItem = NULL;
    if (iconBuf) {
        FILL_NEW_ITEM(newItem, iconBuf, iconSize);
        pNewItem = &newItem;
    }

    Unk_SaveDataDialogItems items;
    __builtin_memset(&items, 0, sizeof(items));
    items.field_00 = userId;
    items.field_08 = NULL;
    items.field_10 = dirName;
    items.field_18 = 1;
    items.field_20 = pNewItem;

    Unk_SaveDataDialogErrorParam error;
    __builtin_memset(&error, 0, sizeof(error));
    error.field_00 = errorCode;

    param.field_48 = &items;
    param.field_60 = &error;

    int ret = sceSaveDataDialogOpen(&param);
    CHECK_OPEN(ret, "OpenDialogError", 0x109);
}

// @func 0x00811480
void OpenDialogSystemMessage(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                             uint32_t sysMsgType, uint64_t value, void* iconBuf, size_t iconSize)
{
    Unk_SaveDataDialogParam param;
    Unk_SaveDataDialogParamInit(&param);

    Unk_SaveDataDialogAnimParam anim;
    __builtin_memset(&anim, 0, sizeof(anim));

    param.field_34 = 3;
    param.field_38 = dispType;
    param.field_40 = &anim;

    Unk_SaveDataDialogNewItem newItem;
    __builtin_memset(&newItem, 0, sizeof(newItem));
    bool hasNewItem = false;
    if (iconBuf) {
        FILL_NEW_ITEM(newItem, iconBuf, iconSize);
        hasNewItem = true;
    }

    Unk_SaveDataDialogItems items;
    __builtin_memset(&items, 0, sizeof(items));
    items.field_00 = userId;
    items.field_08 = NULL;
    items.field_10 = dirName;
    if (dirName)
        items.field_18 = dirName->field_00[0] != 0;
    items.field_20 = hasNewItem ? &newItem : NULL;

    Unk_SaveDataDialogSysMsgParam sysMsg;
    __builtin_memset(&sysMsg, 0, sizeof(sysMsg));
    sysMsg.field_00 = sysMsgType;
    sysMsg.field_08 = value;

    param.field_48 = &items;
    param.field_58 = &sysMsg;

    int ret = sceSaveDataDialogOpen(&param);
    CHECK_OPEN(ret, "OpenDialogSystemMessage", 0x13e);
}

// @func 0x00811690
// The fifth argument (r8) is never read.  UNRESOLVED: its role.
void OpenDialogUserMessage(uint32_t dispType, int32_t userId, const Unk_SaveDataDirName* dirName,
                           const char* message, uint64_t unused, void* iconBuf, size_t iconSize)
{
    (void)unused;
    Unk_SaveDataDialogParam param;
    Unk_SaveDataDialogParamInit(&param);

    Unk_SaveDataDialogAnimParam anim;
    __builtin_memset(&anim, 0, sizeof(anim));

    param.field_34 = 2;
    param.field_38 = dispType;
    param.field_40 = &anim;

    Unk_SaveDataDialogNewItem newItem;
    __builtin_memset(&newItem, 0, sizeof(newItem));
    bool hasNewItem = false;
    if (iconBuf) {
        FILL_NEW_ITEM(newItem, iconBuf, iconSize);
        hasNewItem = true;
    }

    Unk_SaveDataDialogItems items;
    __builtin_memset(&items, 0, sizeof(items));
    items.field_00 = userId;
    items.field_08 = NULL;
    items.field_10 = dirName;
    if (dirName)
        items.field_18 = dirName->field_00[0] != 0;
    items.field_20 = hasNewItem ? &newItem : NULL;

    Unk_SaveDataDialogUserMsgParam userMsg;
    __builtin_memset(&userMsg, 0, sizeof(userMsg));
    userMsg.field_08 = message;

    param.field_48 = &items;
    param.field_50 = &userMsg;

    int ret = sceSaveDataDialogOpen(&param);
    CHECK_OPEN(ret, "OpenDialogUserMessage", 0x172);
}
