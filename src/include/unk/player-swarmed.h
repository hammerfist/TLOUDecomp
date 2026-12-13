// TU 524. Process and state names from type records, controller name inferred.
#pragma once
#include "unk/player-push-object.h"

struct ProcessPushEnemiesAway : Process {
    ~ProcessPushEnemiesAway() override;
    void vf_70() override;
    virtual void vf_180();
    virtual void vf_188();
    U8 fields[0x100-sizeof(Process)];
    struct Waiting : Unk_ProcessStateObj {
        ~Waiting() override;
        void Update() override;
    };
    struct Pushing : Unk_ProcessStateObj {
        ~Pushing() override;
        void Enter() override;
        void Update() override;
    };
};
struct Unk_MeleeSwarmed : Unk_PlayerStateBase {
    ~Unk_MeleeSwarmed() override;
    void Enter() override;
    void Exit() override;
    void Update() override;
    U32 frame,phase;
};
extern Unk_StateRecord g_15f3e08,g_15f3e28,g_15f3e48;
void sub_0514c30(Character*,void*,float,float,float);
bool sub_0515370(ProcessPushEnemiesAway*);
bool sub_0515430(ProcessPushEnemiesAway*);



struct Unk_SwarmHistory {
    struct Entry {
        I32 frame;
        Unk_ProcessHandleRec* rec;
        U32 id;
    };
    Entry storage[8];
    I32 first,next,count;
    Entry* data;
    I32 capacity,pad;
    bool repeats;
};
static_assert(sizeof(Unk_SwarmHistory)==0xe8,"history stride");
struct Unk_SwarmCtrl : MoveActionController {
    Unk_SwarmCtrl();
    ~Unk_SwarmCtrl() override;
    void vf_18(intptr_t,uintptr_t,uintptr_t) override;
    virtual void vf_30();
    virtual void vf_38(const Unk_Vec4&);
    virtual void vf_40();
    virtual bool vf_48(void*);
    virtual void vf_50();
    virtual bool vf_58();
    Unk_SwarmHistory uniqueHits,hits;
    bool recovering;
    U8 pad_2f9[7];
    U8 event[0x890];
};
static_assert(sizeof(Unk_SwarmCtrl)==0xb90,"controller size");
extern void *vt_014b3110[], *vt_014b92d0[];
void sub_003c350(void*,int);
void sub_003c7e0(void*);
void sub_003c800(void*,Unk_ProcessHandleRec*,U32);
void sub_05e2ff0(void*);
Character* sub_0095ba0(Process*);
bool sub_049e590(Process*);
void* LookupPointerOrDefault(U32,void*);
void sub_0516190(Unk_SwarmHistory*,Character*,const I32*);
void* sub_0516320(void*,void*);



#include "unk/game-ai.h"
#include "unk/nd-message-manager.h"
extern U8 g_158ad80[],g_15ffd10[];
bool sub_0844430(Unk_NdMessageManager*,U32,Unk_NdMessage*);
bool sub_0841560(Unk_NdMessageManager*,U32);
bool sub_04ad700(Character*);
bool sub_0516770(Unk_MeleeSwarmed*);
void sub_028c780(U32,void* const*,U32,const U64*,void*);
extern void* vt_014bcaf0[];
extern U32 g_15f3d70;
extern Unk_TypeRecord g_15f3d78;
U32 StringToStringId(const char*,bool);
struct Unk_SwarmEvent {
    virtual ~Unk_SwarmEvent();
    U8 data[0x878];
};
