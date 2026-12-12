// Game menu host and page interfaces, t1ps4/src/game/menu (TUs 374, 380).
// NOT an original header. Owner: menu3. [V] observed, [I] inferred.
#pragma once
#include <stdint.h>

struct Unk_WindowContext;

uint32_t sub_02f6c20(const void* page); // [V] selected control id at +0x10 or zero
void sub_0309060(void* host, uint32_t a, uint32_t b);
void* sub_0309370(const void* host); // [V] top page or null
void RunState(void* host, Unk_WindowContext* context, int event);
bool sub_0314600(const void* host);
extern uint8_t g_15ea780[]; // [V] +0x20 returned by 0x3182b0

void* sub_02f63a0(const void* page, uint32_t id);
void sub_02fcb30();
bool sub_0310650(void* host, int event, uint32_t id);
void sub_0313ef0(void* host, Unk_WindowContext* context);

// Menu rendering helpers (TU 382) [I] argument types from 0x313e70.
struct Unk_MenuRect;
void sub_031b2e0(void*, Unk_WindowContext*, void*);
void sub_031be30(void*);
void sub_031c120(void*, Unk_WindowContext*, const Unk_MenuRect*, uint32_t);
void HandleControlClicked(void* host, uint32_t id, uint32_t arg);
void sub_030ff20(void* host);
int sub_0314900(void* host, bool flag, uint32_t unused, bool* out);
void sub_02f7390(void* page, void* context, void* scratch);
void DrawControls(void* page, Unk_WindowContext* win, void* context);
bool sub_030e590();
bool sub_030ef70();
uint32_t sub_03170c0(const void* host); // [V] queried by page update at 0x2f8b97
void* sub_0317340(const void* host);
void sub_031e0f0(void* p, bool b); // TU 382
void sub_032a570(void**, void*, const Unk_MenuRect*, float); // [I] 0x2fbace
void sub_0328420(void** context, void* batch, const void* params); // [I] 0x2fc9a5

void sub_031df40(void* p, const char* name); // TU 382 [V 0x3533e0]
void sub_031be40(void* p, const char* name, bool b, uint32_t c, uint32_t d,
                 float f0, float f1, float f2, float f3); // TU 382
extern uint32_t g_158d384; // [V] second choice in 0x314640

bool sub_03102f0(void* host);
extern uint8_t g_1600908; // [V] alternate initial page at 0x30909c
struct Unk_ProcessHandleRec;
extern Unk_ProcessHandleRec* g_158d388;
extern uint32_t g_158d390; // [V] process identity checked in 0x3171ec


bool sub_03170e0(void* host, uint32_t id);
void sub_0316e10(void* host, int state);

bool sub_0309890(void* host, uint32_t id, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e); // [V] 0x322b2e

void sub_0316fd0(void* host, uint32_t id);
extern uint8_t g_1590222; // [V] 0x3109a9
// [V] 0x30f3a0 constructs two mutable tables from these read-only spans.
// Some spans are shared and the last record straddles the final split.
extern const uint8_t g_10ca700[], g_10ca840[], g_10ca880[], g_10ca330[];

extern void* vt_14a7ff8[];
extern uint32_t g_158d380, g_1590210;
void sub_031aff0(void* renderer); // TU 382
void CreateControlsFromDc(void* host, bool reload);
void sub_03135a0(void* host);
void sub_0313aa0(void* host);
void sub_0313e70(void* host, Unk_WindowContext* context, void* arg);

struct Unk_MenuColorXform;
void sub_0318720(void* host);
void* sub_0315c20(void* out, void* host, const Unk_MenuColorXform* xform);
void sub_0315040(void* host, Unk_WindowContext* win, uint32_t a, uint32_t b, float fade);
void sub_0315ca0(void* host, Unk_WindowContext* win, const Unk_MenuColorXform* xform);

class Unk_14a7e40;
void sub_0316c60(void* host, Unk_WindowContext* win, const Unk_14a7e40* page, const Unk_14a7e40* other);

class Control;
class Unk_MenuDataSource;
struct Unk_MenuControlSettings;
Control* CreateControl(void* host, Unk_MenuControlSettings* settings);
Unk_MenuDataSource* sub_03187d0(void* host, uint32_t type, uint32_t id, uint32_t a, uint32_t b, uint32_t c, uint32_t d);
extern void* vt_14ae708[], *vt_14ae7b0[], *vt_14ae858[], *vt_14ae9d0[], *vt_14aeb20[];
extern void* vt_14ae928[], *vt_14aebc8[], *vt_14aec70[], *vt_14aed18[], *vt_14aedc0[];
extern void* vt_14aef10[], *vt_14aefb8[], *vt_14af060[], *vt_14af108[], *vt_14af1b0[];
extern void* vt_14af258[], *vt_14af300[], *vt_14af450[], *vt_14af4f8[], *vt_14af3a8[];
extern void* vt_14af5a0[], *vt_14aea78[], *vt_14af648[], *vt_14aee68[];

bool sub_031bff0(void* p); // [V] TU 382, 0x345db0

extern float g_158d3a8; // [V] retry time at 0x31539f

extern uint8_t g_15c2610;
void sub_031c0e0(void*, float, float); // TU 382

extern uint8_t g_1519a60[], g_1590221, g_1590223;
extern const uint8_t g_10ca940[], g_10ca960[], g_10ca980[]; // [V] popup parameters, 0x311ab7 etc.

// DC popup parameter blocks used by HandleControlClicked. [V] 32 bytes each.
extern const uint8_t g_10ca620[], g_10ca640[], g_10ca660[], g_10ca680[], g_10ca6a0[], g_10ca6c0[];
extern uint8_t g_1590220;
extern uint8_t g_151b7d4; // [V] 0x30afc1
extern uint8_t g_164a9d8[]; // [V] process reference at 0x30aa17
void sub_0021b20(); // TU 16, CacheBootFiles wrapper
