// gamelib TU 993. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "unk/startup.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/gamelib-tasks.h"
#include "unk/state-script.h"
#include "unk/msg.h"
#include "../../shared/corelib/job/job-system.h"

// Read-only data referenced by the original image, including the report destination.
extern const char g_114c413[];
extern const char g_108e124[];
extern const char* const g_1512fd8;
extern const char* const g_14e94a0[10];

void sub_09ae9b0(const U8*, U32, const char*, int, char**);
void sub_0c01480(Unk_0c01480*);
void sub_0c014e0(Unk_0c01480*, const U8*, int);
void sub_0c015e0(Unk_0c01480*);
int sub_0c01780(const Unk_0c01480*, const U8*, int);
void sub_0a4ed60(U32);
void sub_0a72cb0(void*, void*, int, int);
Process* sub_0866f30(Process*);
int sub_006dc00(char*, const char*, ...);
bool sub_0917800();   // 0x917800 havok-alloc-base.cpp: out-of-memory flag (mov al return)
U32 sub_0918580(char*, U32);

struct Unk_ReportFrame {
    U64 address;
    U32 offset;
    U32 pad_0c;
    char symbol[0x108];
};
static_assert(sizeof(Unk_ReportFrame) == 0x118, "stack record stride");
