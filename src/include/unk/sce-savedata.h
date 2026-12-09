// Provisional declarations for the libSceSaveDataDialog imports used by
// shared/src/gamelib/save (savegui.cpp TU 840, savestatemachine.cpp TU 990).
// Project-written, NOT a Sony header.  Owner: o55-gsave-1.
//
// Import names are NID-resolved (nid_names table).  Prototypes are INFERRED from
// register usage at the call sites.  Struct type names are placeholders (Unk_*);
// field names are field_<offset> with the role observed in TU 840 in a comment, and
// only offsets the code writes are declared.  Sizes come from the zero-fill stores.
#pragma once

#include <stddef.h>
#include <stdint.h>

// 0x30 bytes at the start of the dialog parameter block.  [V 0x810b80]
struct Unk_CommonDialogBaseParam {
    uint64_t field_00;          // +0x00 0x30 (INFERRED: structure size)
    uint8_t  pad_08[0x24];
    uint32_t field_2c;          // +0x2c 0xc0d1a109 + low 32 bits of this struct's address
};

// 0x28 bytes.  [V 0x810b80: field_00 = 1, field_04 = 0]
struct Unk_SaveDataDialogAnimParam {
    uint32_t field_00;
    uint32_t field_04;
    uint8_t  pad_08[0x20];
};

// 0x38 bytes.  [V 0x810b80]
struct Unk_SaveDataDialogNewItem {
    const char* field_00;       // +0x00 text from the "common" text db (sub_0be50f0)
    void*       field_08;       // +0x08 caller's buffer (INFERRED: icon data)
    size_t      field_10;       // +0x10 caller's size  (INFERRED: icon size)
    uint8_t     pad_18[0x20];
};

// Directory-name record passed by pointer; only the first byte is read here
// (0x811480: count = name[0] != 0).  Full size UNRESOLVED.
struct Unk_SaveDataDirName {
    char field_00[1];
};

// 0x60 bytes.  [V 0x810b80, 0x8110a0]
struct Unk_SaveDataDialogItems {
    int32_t                    field_00;   // +0x00 user id
    uint8_t                    pad_04[4];
    const void*                field_08;   // +0x08 always NULL here
    const Unk_SaveDataDirName* field_10;   // +0x10 directory names
    uint32_t                   field_18;   // +0x18 directory name count
    uint8_t                    pad_1c[4];
    Unk_SaveDataDialogNewItem* field_20;   // +0x20 optional new item
    uint32_t                   field_28;   // +0x28 5 in OpenDialogList, else 0
    uint8_t                    pad_2c[4];
    const void*                field_30;   // +0x30 always NULL here
    uint32_t                   field_38;   // +0x38 always 0 here
    uint8_t                    pad_3c[0x24];
};

// 0x30 bytes, mode 2.  [V 0x810f00, 0x811690]
struct Unk_SaveDataDialogUserMsgParam {
    uint32_t    field_00;       // +0x00 1 in 0x810f00, 0 in 0x811690
    uint8_t     pad_04[4];
    const char* field_08;       // +0x08 message text
    uint8_t     pad_10[0x20];
};

// 0x30 bytes, mode 3.  [V 0x810d60, 0x811480]
struct Unk_SaveDataDialogSysMsgParam {
    uint32_t field_00;          // +0x00 message type (caller's value)
    uint8_t  pad_04[4];
    uint64_t field_08;          // +0x08 caller's value (0x811480)
    uint8_t  pad_10[0x20];
};

// 0x24 bytes, mode 4.  [V 0x811290]
struct Unk_SaveDataDialogErrorParam {
    int32_t field_00;           // +0x00 error code
    uint8_t pad_04[0x20];
};

// 0x30 bytes, mode 5.  [V 0x8110a0]
struct Unk_SaveDataDialogProgressParam {
    uint8_t  pad_00[0x10];
    uint32_t field_10;          // +0x10 1
    uint8_t  pad_14[0x1c];
};

// 0x98 bytes passed to sceSaveDataDialogOpen.  [V 0x810b80..0x811690]
struct Unk_SaveDataDialogParam {
    Unk_CommonDialogBaseParam        field_00;   // +0x00
    uint32_t                         field_30;   // +0x30 0x98 (INFERRED: structure size)
    uint32_t                         field_34;   // +0x34 mode: 1 list, 2 user msg, 3 system msg, 4 error, 5 progress bar
    uint32_t                         field_38;   // +0x38 caller's first argument
    uint8_t                          pad_3c[4];
    Unk_SaveDataDialogAnimParam*     field_40;   // +0x40
    Unk_SaveDataDialogItems*         field_48;   // +0x48
    Unk_SaveDataDialogUserMsgParam*  field_50;   // +0x50
    Unk_SaveDataDialogSysMsgParam*   field_58;   // +0x58
    Unk_SaveDataDialogErrorParam*    field_60;   // +0x60
    Unk_SaveDataDialogProgressParam* field_68;   // +0x68
    uint8_t                          pad_70[0x28];
};

// Inline initialiser expanded at every sceSaveDataDialogOpen call site: zero the block,
// then fill the 0x30 header (size, address-derived check word) and the size word.
// INFERRED: an inline function of the original SDK header (it is not a call in the image).
static inline void Unk_SaveDataDialogParamInit(Unk_SaveDataDialogParam* p)
{
    __builtin_memset(p, 0, sizeof(*p));
    p->field_00.field_00 = sizeof(p->field_00);
    p->field_00.field_2c = (uint32_t)(uintptr_t)&p->field_00 + 0xc0d1a109u;
    p->field_30 = sizeof(*p);
}

extern "C" {
int sceSaveDataDialogInitialize(void);                                 // 0x1086620 stub
int sceSaveDataDialogTerminate(void);                                  // 0x1086640 stub
int sceSaveDataDialogOpen(const Unk_SaveDataDialogParam* param);       // 0x1086630 stub
}
