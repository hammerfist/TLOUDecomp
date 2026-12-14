// gamelib TU 851. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/game-object.h"
#include "unk/gamelib-tasks.h"
#include "../../shared/corelib/system/platform/thread-ps4.h"

extern U8 g_14e40c0[], g_164a780[], g_1520750, g_1637a78;
extern U8 g_164a910, g_164aa00;
extern U32 g_164aa04, g_164aa08;
extern float g_1526220, g_1520540, g_181a770[];
extern Unk_ProcessHandle g_164a9d8, g_164a9e8;
inline void* operator new(size_t, void* p) noexcept { return p; }
void sub_0a7ddc0(Process*);
bool sub_0a7ddf0(const Process*, const I32*);
const char* sub_0a7f210(const Process*);
extern Unk_TypeRecord g_164aa10;
extern Unk_StateRecord g_164aab8, g_164aad8, g_164aaf8, g_164ab18;
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
struct Unk_LevelMgr;
struct Unk_NdMessageManager;
struct Unk_WantLoadRec_7a6650;
struct Unk_LoadRegistry;
struct Unk_LoadRegionQuery;
class SsInstance;
class NdMusicManager;
struct TaskView { float pos[4], rot[4]; };
TaskView sub_074a020(I32);
void sub_0777390(Unk_SsManager*, U32, const Unk_BoxedValue*, const Unk_BoxedValue*,
                 const Unk_BoxedValue*, const Unk_BoxedValue*);
void sub_0becb20(BoxedValue*, Unk_ProcessHandle);
bool sub_0becf20(const BoxedValue*, bool);
void sub_08442d0(Unk_NdMessageManager*);
Level* sub_079f680(const Unk_LevelMgr*, U32);
bool sub_08f9a40(const Level*);
void sub_0831390(U32);
void sub_0793f50(Unk_LoadRegistry*, const Unk_LoadRegionQuery*);
void sub_07a6650(Unk_WantLoadRec_7a6650*, U64, U64);
void sub_0bc8260(U32, Unk_ProcessHandle, U32, float, float);
void sub_0bc8410(U32, U32, const I32*, U32, float);
float sub_0bc8b20(int);
void sub_0bca420(U32, U8*, const U8*, U32, const I32*, float);
void sub_0bcb980(U8*, const U8*);
void MusicMode(NdMusicManager*, I32) asm("_ZN14NdMusicManager11sub_0727c90Ei");
I32 sub_01316e0(char*, const char*, ...);
I32 sub_0007af0(char*, const char*, ...);
extern "C" int snprintf(char*, size_t, const char*, ...);
SsInstance* sub_0764c10(Process*);
bool sub_0764980(SsInstance*, U32, bool);
const void* sub_0bc4d50(U32, U32, const void*);
void sub_0c84610(U32);
void sub_0c84a70(const char*, ...);
void sub_0838740(Process*);
void* sub_08385d0(void*);

// Nested state names and slots from 0x8394b0 and tables 0x14e3fa0..0x14e4078.
class NdTaskManager
{
public:
    class Active : public Unk_ProcessStateObj
    {
    public:
        ~Active();
        void OnEvent(Unk_Event*);
        void Enter();
        void Exit();
        void Update();
    };
    class Fail : public Unk_ProcessStateObj
    {
    public:
        ~Fail();
        void OnEvent(Unk_Event*);
        void Enter();
        void Exit();
        void Update();
    };
    class Complete : public Unk_ProcessStateObj
    {
    public:
        ~Complete();
        void Update();
    };
    class ErrorState : public Unk_ProcessStateObj
    {
    public:
        ~ErrorState();
        void Update();
    };
};
