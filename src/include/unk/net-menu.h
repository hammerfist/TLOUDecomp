// Recovered interfaces, net-menu.cpp TU 435. [V] offsets, [I] names and types.
#pragma once
#include <stdint.h>

void SetBanPopup();
void sub_0409f90(void* p, int key, int a, int b, uint32_t id, const void* arg);
void sub_040a020(void* p);
bool sub_040a080(void* event, int* value, int count);
int sub_040a0d0();
void sub_040a320(uint32_t page);
extern char g_15dda00[];
extern uint32_t g_15ddb00;
extern uint32_t g_15dd9e4;
extern int32_t g_15dd9e8;
extern uint8_t g_15deb5c[];
// [V 0x40a3a0] only the low 32 bits of the local member ID are sent.
void sub_037c130(uint32_t code, const void* data, int bytes);
void sub_0416250(void* state, uint32_t id, int value);

#include "unk/game-menu.h"

struct Unk_NetMenuHandler;
struct Unk_NetMenuEvent
{
    int event;
    uint32_t m_04;
    int64_t value;
    Unk_031cd10Params params;
    uint32_t m_3c;
    uint32_t m_40;
    uint32_t m_44;
    const char* text;
    uint32_t m_50, m_54, m_58;
    int m_5c, m_60, m_64;
    uint8_t pad_68[0x28];
    const Unk_NetMenuHandler* handler;
    int m_98, m_9c;
    const void* arg;
};
static_assert(offsetof(Unk_NetMenuEvent, handler) == 0x90, "dispatch at 0x40a020");
static_assert(offsetof(Unk_NetMenuEvent, arg) == 0xa0, "argument at 0x409f90");
static_assert(sizeof(Unk_NetMenuEvent) == 0xa8, "menu event size");
static_assert(offsetof(Unk_NetMenuEvent, text) == 0x48, "menu event");
extern int g_15dd9c4;

struct Unk_040f070List { int count; const uint32_t* keys; };

struct Unk_NetMenuHandler
{
    int key;
    uint32_t pad_04;
    void (*dispatch)(Unk_NetMenuEvent*);
    uint32_t label;
    uint32_t pad_14;
};
static_assert(sizeof(Unk_NetMenuHandler) == 0x18, "net menu handler stride");
extern const Unk_NetMenuHandler g_151f840[]; // [V 0x409ff7] null dispatch terminates

extern float g_15dd5a4;
void sub_03e71a0(); // [V 0x40a8f6] current selection changed
void* sub_0409f00(void* p);

extern int g_15dd9f0, g_15dd9ec;
extern uint32_t g_15dd580[][3];

// TU 435. Row order is rebuilt by event 9 in 0x40d550.
struct Unk_NetSessionMemberList;
struct Unk_NetSessionMember;
struct Unk_NetMenuRow { uint32_t index; uint8_t flag, pad[3]; };
extern Unk_NetSessionMemberList g_15dd5a8;
extern int g_15dd918, g_15dd9a0, g_15dd9a4;
extern Unk_NetMenuRow g_15dd920[];
void sub_040ce30(Unk_NetMenuEvent*);
void sub_040d260(Unk_NetSessionMember*, bool);
uint32_t sub_040d430(uint32_t first, uint32_t last, float t);
void sub_09a2760(uint64_t* tick);
void sub_03f3fb0(void* mgr, char* buf, int capacity, const char* name, const void* data);
void sub_0c0ccb0(void* list);
bool sub_0c0d570(const void* entry);
bool sub_0c0d940(const void* entry);
void* sub_0c0d7f0(void* list, void* social, uint64_t id);

extern int g_15dd9a8, g_15dd9b8, g_15dd9bc;

struct Unk_TextureMap;
Unk_TextureMap* GetFriendIconTexture(const void* pFriend, bool* pending);
struct Unk_0399560Story { const char* image; uint32_t text; };
const Unk_0399560Story* GetCurrentStory(void* mgr, int index);
const Unk_0399560Story* sub_0399690(void* mgr, int index);
void sub_039c960(void* mgr, char* buf, int capacity, uint32_t key);
void sub_0394d90(void* mgr, int value);
void sub_03b6540(int value);
void sub_03b7f30(int value);
extern const char* const g_14b2530[];
extern int g_15dd9c8;

float sub_0398a00(void* mgr, int index);
float sub_0398810(void* mgr, int index);
float sub_0398910(void* mgr, int index);
float sub_0399790(void* mgr, int type, int index, float scale);
float sub_03999a0(void* mgr, int type, int index, float scale);

extern int g_15dd9cc, g_15dd9d0;
extern bool g_15dd9d4;
const uint32_t* sub_039bb40(void* mgr, uint32_t id);
void sub_039b530(void* mgr, int value);
bool sub_0396380(void* mgr, int index);
const char* GetClanMemberName(void* player, int index);
int GetCurrentEventResult(void* mgr, void* entry, int value);
int sub_0398790(void* mgr);
bool sub_0c0e6d0(void* dialog);
bool sub_0c0e7b0(void* dialog, bool closing);

extern int g_15dd9c0, g_15dd9d8, g_151f83c, g_15dd9dc, g_15dd9e0;
extern int g_15dd560;
struct Unk_NetMenuHost;
extern Unk_NetMenuHost g_15d1a58;
void sub_03e6ad0(void* mgr, uint32_t id);
void sub_03bbcc0(void* mgr, int value);
uint32_t sub_03bbdf0(void* mgr);
class Unk_1520b80;
int sub_0996170(Unk_1520b80* self);
bool sub_0317b20(void* host, uint32_t id, void (*fn)(const int32_t*), void* user);
struct Unk_NetMenuPrompt
{
    const char* button;
    int index;
    uint32_t id, label;
    bool enabled;
};
static_assert(sizeof(Unk_NetMenuPrompt) == 24, "prompt stride");
extern Unk_NetMenuPrompt g_15dd7d8[13];
