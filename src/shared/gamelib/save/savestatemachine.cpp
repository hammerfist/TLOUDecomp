// shared/src/gamelib/save/savestatemachine.cpp (TU 990, 0x967c70..0x969e59, 16 functions).
// Reconstruction by o55-gsave-1.  Path from the assert strings.
//
// The load and save state machines of the save manager.  Both share a base layout (see
// unk/save.h): owner pointer, flag bytes, state, step, a file handle and an async file op.
// Worker state and dialog result layouts inferred from the two update switches.
//
// Names with image evidence: m_fileHandle and m_isMounted (assert expressions in the
// updates).  Everything else is a placeholder or INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"     // g_1524a70 (field_28: file system)
#include "unk/ndlib-io.h"    // Unk_FileSystem
#include "unk/save.h"

static inline Unk_FileSystem* FileSystem() { return g_1524a70.field_28; }

// @func 0x00967c70 sym=_ZN14Unk_SaveSmBaseC1EPv
// No callers in the image (inlined into the derived constructors).
Unk_SaveSmBase::Unk_SaveSmBase(void* pOwner)
{
    m_pOwner = pOwner;
    field_08 = false;
    m_isMounted = false;
    field_0b = true;
    m_state = 0;
    field_10 = -1;
    field_18 = 0;
}

// @func 0x00967ca0
// No callers in the image.
void Unk_SaveSmBase::Start(bool arg)
{
    field_08 = false;
    m_isMounted = false;
    field_0a = false;
    field_0b = arg;
    field_18 = 0;
    field_10 = -1;
}

// @func 0x00967cc0
// No callers in the image.
void Unk_SaveSmBase::sub_0967cc0(uint32_t a, int32_t b)
{
    field_18 = a;
    field_10 = b;
    field_14 = 6;
}

// @func 0x00967cd0
// No callers in the image.
int Unk_SaveSmBase::OpenFile(const char* path, uint32_t flags)
{
    return FileSystem()->sub_0a489b0(path, &m_fileHandle, flags, 0);
}

// @func 0x00967cf0
// No callers in the image.
void Unk_SaveSmBase::CloseFile()
{
    FileSystem()->sub_0a48ab0(m_fileHandle);
    m_fileHandle = 0;
}

// @func 0x00967d20
// No callers in the image.
void Unk_SaveSmBase::ReleaseFileOp()
{
    FileSystem()->ReleaseOp(field_64);
    field_64 = 0;
}

// @func 0x00967d50
bool Unk_SaveSmBase::IsBusy() const
{
    return field_0a || (m_state != 0 && m_state != 0x11);
}

// @func 0x00967d70 sym=_ZN14Unk_SaveSmLoadC1EPv
Unk_SaveSmLoad::Unk_SaveSmLoad(void* pOwner) : Unk_SaveSmBase(pOwner)
{
    field_14 = 0;
}

// @func 0x00967d90
void Unk_SaveSmLoad::Start(bool arg, bool arg2)
{
    Unk_SaveSmBase::Start(arg);
    m_state = 0;
    field_14 = 0;
    field_68 = arg2;
}

// @func 0x00967dc0
void Unk_SaveSmLoad::sub_0967dc0(int32_t a, uint32_t b)
{
    // One 32-bit store clears the four flag bytes.  INFERRED: the original clears them as
    // a unit (separate byte assignments compile to four byte stores).
    __builtin_memset(&field_08, 0, 4);
    field_10 = a;
    m_state = 9;
    field_18 = b;
}

// @func 0x00968b30 sym=_ZN14Unk_SaveSmSaveC1EPv
Unk_SaveSmSave::Unk_SaveSmSave(void* pOwner) : Unk_SaveSmBase(pOwner)
{
    field_68 = 0;
    field_70 = false;
    field_10 = 10;
    field_14 = 0;
}

// @func 0x00968b60
void Unk_SaveSmSave::Start(bool arg)
{
    Unk_SaveSmBase::Start(arg);
    m_state = 0;
    field_10 = 10;
    field_14 = 0;
    field_68 = 0;
    field_70 = false;
}

// @func 0x00968b90
void Unk_SaveSmSave::sub_0968b90(int32_t a, uint32_t b)
{
    // One 32-bit store clears the four flag bytes.  INFERRED: the original clears them as
    // a unit (separate byte assignments compile to four byte stores).
    __builtin_memset(&field_08, 0, 4);
    field_10 = a;
    m_state = 9;
    field_18 = b;
    field_14 = 0;
    field_70 = false;
}

// @func 0x00969e50
// No callers in the image.
uint64_t Unk_SaveSmSave::sub_0969e50() const
{
    return field_68 << 15;
}


#include "unk/assert.h"
#include "unk/text.h"
#include "unk/sce-savedata.h"
#include <stdio.h>
#include <string.h>
using Worker=Unk_SaveWorker;
using Story=Unk_SaveStoryId;
using Byte=uint8_t;
using Dir=Unk_SaveDataDirName;
using Sm=Unk_SaveSmBase;
struct Unk_SavePayload { Byte* data; uint32_t size; };
void sub_080fa30(Worker*,bool);
void sub_080edf0(Worker*,const char*,...);
void sub_080eac0(Worker*,const char*,...);
char* sub_080f610(Worker*,char*,size_t,unsigned,const Story&);
bool sub_080f680(Worker*,const char*);
int sub_080f6e0(Worker*,const char*,const Story&);
int sub_0810090(Worker*,void*,unsigned);
void sub_08103a0(Worker*,void*);
bool sub_080f5b0(Unk_SavePayload*);
SaveBuffer** sub_080ca80(Byte**);
extern "C" void readStory(void*,void*) asm("_Z8GetStoryPv");
void sub_0c84610(uint32_t);
void sub_0c84a70(const char*,...);
extern "C" {
int sceSaveDataDialogUpdateStatus();
int sceSaveDataDialogGetResult(void*);
int sceSaveDataDialogIsReadyToDisplay();
int sceSaveDataDialogProgressBarSetValue(int,unsigned);
int sceSaveDataDialogClose(void*);
}
#define SM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/save/savestatemachine.cpp"
// The expression text is the original's, not the C++ written here.
#define SM_CHECK(cond,text,line) RECON_ASSERT((cond),text,SM_FILE,"Update",line)
#define SM_CHECKF(cond,text,line,...) RECON_ASSERTF((cond),text,SM_FILE,"Update",line,__VA_ARGS__)
template<class T> static inline T& at(void* p,int offset) {
    return *(T*)((Byte*)p+offset);
}
static inline void* mountInfo(Sm* s) { return (Byte*)s+32; }
static inline void finishMount(Sm* s,Worker* w) {
    sub_08103a0(w,mountInfo(s));
    s->m_isMounted=false;
}
static inline void closeProgress(Sm* s,int line) {
    alignas(32) Byte param[40]={};
    at<unsigned>(param,0)=s->field_18>>31;
    int ret=sceSaveDataDialogClose(param);
    SM_CHECKF(ret==0,"ret == SCE_OK",line,"sceSaveDataDialogClose() returned %s",sub_080c170(ret));
    s->field_0a=false;
}
static inline int dialogResult(char* name,void* param,int line) {
    alignas(32) Byte result[72]={};
    if (name) memset(name,0,32);
    if (param) memset(param,0,0x530);
    at<char*>(result,16)=name;
    at<void*>(result,24)=param;
    int ret=sceSaveDataDialogGetResult(result);
    SM_CHECKF(ret==0,"ret == SCE_OK",line,"sceSaveDataDialogGetResult() returned %s",sub_080c170(ret));
    return at<int>(result,4);
}
static inline void failIO(Sm* s,const char* msg) {
    sub_0c84610(6);
    sub_0c84a70("%s",msg);
    s->field_18=0x809f000f;
    s->field_10=-1;
    s->field_14=6;
}
static void loadWork(Unk_SaveSmLoad* s,Worker* w) {
    auto& payload=at<Unk_SavePayload>(w,24);
    switch (s->field_14) {
    case 0:
        s->field_14=1;
        if (!s->m_fileHandle) {
            char path[1024];
            snprintf(path,sizeof path,"%s/USR-DATA",(char*)mountInfo(s));
            if (s->OpenFile(path,0)>0) failIO(s,"Load: open USR-DATA failed\n");
            else FileSystem()->ReadAsync(s->m_fileHandle,payload.data,payload.size+0x24,&s->field_64,0,0);
            break;
        }
        // fall through
    case 1: {
        int error=0;
        int64_t count=0;
        if (FileSystem()->sub_0a495b0(s->field_64,&error,&count)) {
            s->ReleaseFileOp();
            s->CloseFile();
            sceSaveDataDialogProgressBarSetValue(0,100);
            s->field_14=2;
        } else if (error>0) failIO(s,"Load: read USR-DATA failed\n");
        else if (s->field_0a) sceSaveDataDialogProgressBarSetValue(0,unsigned(count)*100/payload.size);
        break;
    }
    case 2:
        if (!sub_080f5b0(&payload)) failIO(s,"Load: decrypt failed\n");
        else {
            s->field_14=6;
            if (at<int>(w,16)!=10) {
                alignas(16) int story[4];
                readStory(story,sub_080ca80(&payload.data));
                SM_CHECK(story[0]==at<int>(w,8),"story == m_pWorker->m_story",0x174);
            }
        }
        break;
    case 6:
        SM_CHECK(s->m_isMounted,"m_isMounted",0x17b);
        finishMount(s,w);
        s->field_14=7;
        s->m_state=s->field_0a ? 6:17;
        break;
    default: SM_CHECKF(false,"false",0x188,"SaveStateMachine m_fileStep state machine is in an invalid state");
    }
}

// @func 0x00967de0
int sub_0967de0(Unk_SaveSmLoad* s) {
    int status=sceSaveDataDialogUpdateStatus();
    auto w=(Worker*)s->m_pOwner;
    char* name=(char*)w+0x540;
    auto dir=(Dir*)name;
    int& slot=at<int>(w,16);
    Story& story=at<Story>(w,8);
    int user=at<int>(w,52);
    if (SaveManager::s_options.field_02)
        sub_080edf0(w,"Load: state=%u step=%u\n",s->m_state,s->field_14);
    switch (s->m_state) {
    case 0:
        sub_080fa30(w,s->field_0b);
        if (s->field_0b) {
            if (at<int>(w,0x538)) { s->m_state=1; break; }
        } else {
            sub_080f610(w,name,32,slot,story);
            if (sub_080f680(w,name)) { s->m_state=4; break; }
        }
        s->field_18=0x809f0008;
        sub_080eac0(w,"No data to load (m_dataId = %d, now invalid)\n",slot);
        slot=-1;
        s->m_state=17;
        break;
    case 1:
        OpenDialogList(2,user,(Dir*)((Byte*)w+0x138),at<int>(w,0x538),nullptr,0);
        s->m_state=2;
        break;
    case 2:
        if (status==3) {
            alignas(32) Byte param[0x530];
            int result=dialogResult(name,param,0xd6);
            if (!result) s->m_state=3;
            else {
                if (result==1) s->field_18=1;
                else SM_CHECKF(false,"false",0xe3,"sceSaveDataDialogGetResult(): unexpected result code 0x%x\n",result);
                s->m_state=17;
            }
        }
        break;
    case 3:
        if (status==2) {
            if (sceSaveDataDialogIsReadyToDisplay()>0) s->m_state=4;
        } else if (status==3) {
            OpenDialogProgressBar(2,user,dir,nullptr,0);
            s->field_0a=true;
        }
        break;
    case 4:
        if (s->field_0b) slot=at<int>(w,20)=sub_080f6e0(w,name,story);
        s->field_18=sub_0810090(w,mountInfo(s),1);
        if (!s->field_18) {
            s->m_isMounted=true;
            SM_CHECK(s->m_fileHandle==0,"m_fileHandle == 0",0x112);
            s->field_14=0;
            s->m_state=5;
        } else s->m_state=s->field_0a?6:17;
        break;
    case 5: loadWork(s,w); break;
    case 6:
        if (status==3) {
            SM_CHECKF(!s->field_68,"!m_loadingDuringBoot",0x19c,"We can't be showing a progress bar if we're loading during boot!");
            sub_080edf0(w,"load job result: %s\n",sub_080c170(0));
            s->m_state=17;
        } else if (status==2 && s->field_0a) closeProgress(s,0x197);
        break;
    case 9:
        s->m_state=status ? s->field_10 : (sub_0810b10()?17:16);
        break;
    case 10:
        if (status!=2) { OpenDialogError(2,user,dir,s->field_18,nullptr,0); s->m_state=14; }
        break;
    case 12:
        if (status!=2) { OpenDialogSystemMessage(2,user,nullptr,1,0,nullptr,0); s->m_state=14; }
        break;
    case 13:
        if (status!=2) {
            OpenDialogUserMessage(2,user,dir,sub_0be50f0(&g_1a89460,0x2304b059),0,nullptr,0);
            s->m_state=15;
        }
        break;
    case 14: case 15:
        if (status==3) {
            dialogResult(nullptr,nullptr,s->m_state==14?0x1e3:0x202);
            g_saveMgr.sub_0809f50();
            s->m_state=17;
        }
        break;
    case 16: if (status==1) s->m_state=s->field_10; break;
    default: s->field_08=true;
    }
    return 0;
}
#include "unk/hash.h"
bool sub_080cbb0(Worker*);
int sub_080f980(Worker*,const Story&,char*);
void sub_0810570(Worker*,const char*,bool);
int sub_0810680(Worker*,void*);
void sub_08107b0(Worker*,void*);
void sub_0810930(Worker*);
bool sub_080f550(Unk_SavePayload*);
extern Byte* g_1647ac8;
extern int g_1647ad0;

static void saveFailure(Sm* s,const char* msg,unsigned code=0x809f000f) {
    sub_0c84610(6);
    sub_0c84a70("%s",msg);
    s->field_18=code;
    s->field_10=10;
    s->field_14=6;
}
static void checkStory(Worker* w,int line) {
    if (at<int>(w,16)==10) return;
    alignas(16) int story[4];
    readStory(story,sub_080ca80(&at<Byte*>(w,24)));
    SM_CHECK(story[0]==at<int>(w,8),"story == m_pWorker->m_story",line);
}
static void saveWork(Unk_SaveSmSave* s,Worker* w) {
    auto& payload=at<Unk_SavePayload>(w,24);
    auto fs=FileSystem();
    char path[1024];
    int error=0;
    int64_t count=0;
    auto& iconId=at<uint32_t>(w,0xc0);
    switch (s->field_14) {
    case 0:
        sub_0810680(w,mountInfo(s));
        SM_CHECK(s->m_fileHandle==0,"m_fileHandle == 0",0x30d);
        s->field_14=1;
        break;
    case 1:
        if (!s->m_fileHandle) {
            snprintf(path,sizeof path,"%s/USR-DATA",(char*)mountInfo(s));
            if (s->OpenFile(path,0x241)>0) saveFailure(s,"Save: open USR-DATA failed\n");
            else {
                checkStory(w,0x325);
                if (!sub_080f550(&payload)) saveFailure(s,"Save: encrypt failed\n");
                else fs->WriteAsync(s->m_fileHandle,payload.data,payload.size+0x24,&s->field_64,0);
            }
        } else if (fs->sub_0a495b0(s->field_64,&error,&count)) {
            s->ReleaseFileOp();
            s->CloseFile();
            sceSaveDataDialogProgressBarSetValue(0,100);
            s->field_14=2;
        } else if (error>0) saveFailure(s,"Save: write USR-DATA failed\n");
        else if (s->field_0a) sceSaveDataDialogProgressBarSetValue(0,unsigned(count)*100/payload.size);
        break;
    case 2:
        if (!sub_080f5b0(&payload)) saveFailure(s,"Save: decrypt failed\n");
        else {
            s->field_14=3;
            checkStory(w,0x36d);
        }
        break;
    case 3:
        snprintf(path,sizeof path,"%s/ICN-ID",(char*)mountInfo(s));
        s->field_14=4;
        if (s->OpenFile(path,0)<=0) {
            if (fs->sub_0a48c00(s->m_fileHandle,&iconId,4,&count,0,0)<=0 && count==4 &&
                iconId==sub_0c68770((char*)payload.data+0x508,0)) {
                sub_080edf0(w,"Icon is current\n");
                s->field_14=6;
            }
            s->CloseFile();
        }
        break;
    case 4:
        iconId=sub_0c68770((char*)payload.data+0x508,0);
        snprintf(path,sizeof path,"%s/ICN-ID",(char*)mountInfo(s));
        if (s->OpenFile(path,0x241)>0) saveFailure(s,"Save: open ICN-ID failed\n",0x809f000e);
        else {
            if (fs->sub_0a48d30(s->m_fileHandle,&iconId,4,0)>0) saveFailure(s,"Save: write ICN-ID failed\n");
            else s->field_14=5;
            s->CloseFile();
        }
        break;
    case 5:
        sub_08107b0(w,mountInfo(s));
        s->field_14=6;
        break;
    case 6:
        SM_CHECK(s->m_isMounted,"m_isMounted",0x3c3);
        finishMount(s,w);
        if (!s->field_18) sub_0810930(w);
        s->field_14=7;
        s->m_state=s->field_0a?6:(int(s->field_18)<0?9:17);
        break;
    default: SM_CHECKF(false,"false",0x3d8,"SaveStateMachine m_fileStep state machine is in an invalid state");
    }
}

// @func 0x00968bb0
int sub_0968bb0(Unk_SaveSmSave* s) {
    int status=sceSaveDataDialogUpdateStatus();
    auto w=(Worker*)s->m_pOwner;
    char* name=(char*)w+0x540;
    auto dir=(Dir*)name;
    Story& story=at<Story>(w,8);
    int user=at<int>(w,52);
    alignas(32) Byte param[0x530];
    alignas(32) Byte result[72]={};
    void* icon=s->field_70?g_1647ac8:nullptr;
    if (SaveManager::s_options.field_02)
        sub_080edf0(w,"Save: state=%u step=%u\n",s->m_state,s->field_14);
    switch (s->m_state) {
    case 0:
        sub_080fa30(w,s->field_0b);
        if (s->field_0b) s->m_state=1;
        else {
            sub_080f610(w,name,32,at<int>(w,16),story);
            s->m_state=4;
        }
        break;
    case 1: {
        char available[32];
        s->field_70=!sub_080f980(w,story,available);
        OpenDialogList(1,user,(Dir*)((Byte*)w+0x138),at<int>(w,0x538),
                       s->field_70?g_1647ac8:nullptr,g_1647ad0);
        s->m_state=2;
        break;
    }
    case 2:
        if (status==3) {
            memset(name,0,32);
            memset(param,0,sizeof param);
            at<char*>(result,16)=name;
            at<void*>(result,24)=param;
            if (sceSaveDataDialogGetResult(result) || at<int>(result,4)) {
                s->field_18=1;
                s->m_state=17;
            } else if (*name) s->m_state=7;
            else {
                int rc=sub_080f980(w,story,name);
                s->field_70=!rc;
                if (rc) {
                    sub_0c84610(6);
                    sub_0c84a70("getDirName: %s\n",sub_080c170(rc));
                }
                s->m_state=rc?17:3;
            }
        }
        break;
    case 3:
        if (status==2) {
            if (sceSaveDataDialogIsReadyToDisplay()>0) s->m_state=4;
        } else if (status==3) {
            OpenDialogProgressBar(1,user,s->field_70?nullptr:dir,icon,g_1647ad0);
            s->field_0a=true;
        }
        break;
    case 4:
        s->field_18=sub_0810090(w,mountInfo(s),!s->field_70 && sub_080f680(w,name)?2:6);
        if (!s->field_18) {
            SM_CHECK(at<uint32_t>(w,32)+0x24<=0x3a000,"file.m_bufferSize + SaveWorker::kCryptPad <= SaveWorker::kMaxFileBufferSize",0x2c8);
            s->m_isMounted=true;
            s->field_14=0;
            s->m_state=5;
        } else if (s->field_18==0x809f000a) {
            s->field_68=at<uint64_t>(s,48);
            if (sub_080cbb0(w)) s->m_state=17;
            else {
                s->field_10=11;
                s->m_state=s->field_0a?6:9;
            }
        } else if (s->field_18==0x809f000f) {
            if (s->field_0a) { s->m_state=6; s->field_10=13; }
            else {
                sub_0810570(w,name,true);
                s->field_70=true;
                s->m_state=4;
            }
        } else s->m_state=s->field_0a?6:17;
        break;
    case 5: saveWork(s,w); break;
    case 6:
        if (status==3) {
            sub_080edf0(w,"save job result: %s\n",sub_080c170(0));
            s->m_state=int(s->field_18)<0?9:17;
        } else if (status==2 && s->field_0a) closeProgress(s,0x3e6);
        break;
    case 7:
        if (status==3) { OpenDialogConfirm(1,user,dir,3u); s->m_state=8; }
        break;
    case 8:
        if (status==3) {
            memset(param,0,sizeof param);
            at<void*>(result,24)=param;
            int rc=sceSaveDataDialogGetResult(result);
            SM_CHECKF(rc==0,"ret == SCE_OK",0x40b,"sceSaveDataDialogGetResult() returned %s",sub_080c170(rc));
            if (!at<int>(result,4) && at<int>(result,8)==1) {
                s->field_70=false;
                s->m_state=3;
            } else {
                s->field_18=1;
                s->m_state=17;
            }
        }
        break;
    case 9:
        s->m_state=status?s->field_10:(sub_0810b10()?17:16);
        break;
    case 10:
        if (status!=2) {
            OpenDialogError(1,user,dir,s->field_18,icon,g_1647ad0);
            s->m_state=14;
        }
        break;
    case 11:
        if (status==2) break;
        if (!status) {
            if (sub_0810b10()) s->m_state=17;
            else { s->field_10=11; s->m_state=16; }
        } else {
            OpenDialogSystemMessage(1,user,dir,8,s->field_68,icon,g_1647ad0);
            s->m_state=14;
        }
        break;
    case 14:
        if (status==3) {
            dialogResult(nullptr,nullptr,0x476);
            g_saveMgr.sub_0809f50();
            s->m_state=17;
        }
        break;
    case 13: case 15:
        if (s->m_state==15) {
            if (status!=3) break;
            dialogResult(nullptr,nullptr,0x4ba);
            g_saveMgr.sub_0809f50();
        } else if (status==2) break;
        sub_0810570(w,name,true);
        s->field_70=true;
        s->m_state=4;
        break;
    case 16: if (status==1) s->m_state=s->field_10; break;
    default: s->field_08=true;
    }
    return 0;
}
