#include "unk/save.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

// SaveWorker (inferred). Offsets are relative to the 0x568-byte allocation in TU 838.
using Worker = Unk_SaveWorker;
using Story = Unk_SaveStoryId;
using Byte = uint8_t;
template<class T> static inline T& at(void* p, int off) {
    return *reinterpret_cast<T*>((Byte*)p + off);
}
class Unk_GameData;
extern Unk_GameData g_1647420;
char* sub_0809680(Unk_GameData*);
extern "C" int sceSysmoduleUnloadModule(uint16_t);
extern "C" int sceSaveDataTerminate();
extern "C" int strcasecmp(const char*,const char*);
void InitializeThreadAllocStack();
void sub_0c7dc10();
void sub_0c823c0(void*);
void sub_0c823f0(uint32_t);
uint64_t NetCryptAndSign(Byte*,uint64_t);
int NetDecryptAndVerify(Byte*,uint64_t);
int sub_0967de0(Unk_SaveSmLoad*);
int sub_0968bb0(Unk_SaveSmSave*);
void sub_080cc00(Worker*);
static inline Unk_SaveSmLoad*& loader(Worker* w) { return at<Unk_SaveSmLoad*>(w,0x128); }
static inline Unk_SaveSmSave*& saver(Worker* w) { return at<Unk_SaveSmSave*>(w,0x130); }
// Slot letters of the two stories; the pointers are read at run time [V 0x80f9e2].
const char* g_1520700 = "0123456789P";
const char* g_1520708 = "ABCDEFGHIJP";
static inline const char* slots(const Story& s) {
    return *(s.m_value == g_1647ac4.m_value ? &g_1520708 : &g_1520700);
}

// @func 0x0080c340
void sub_080c340() {
    sceSysmoduleUnloadModule(0xa0);
    sceSaveDataTerminate();
}

// @func 0x0080ca80
SaveBuffer** sub_080ca80(Byte** data) {
    // The pointer is cleared under a guard of its own, so it has a constructor. [V 0x80caaa]
    struct Current {
        SaveBuffer* m_ptr;
        Current() : m_ptr(nullptr) {}
    };
    static Current current;
    static SaveBuffer task(g_16473e0,0x39800,nullptr);
    task.DebugSetBuffer(*data + 0x588);
    current.m_ptr = &task;
    return &current.m_ptr;
}

// @func 0x0080cb30
void* sub_080cb30(void*) {
    InitializeThreadAllocStack();
    sub_080cc00(g_saveMgr.m_pWorker);
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x0080cb60
bool sub_080cb60(Worker* w) {
    if (loader(w) && loader(w)->IsBusy()) return true;
    if (saver(w) && saver(w)->IsBusy()) return true;
    return false;
}

// @func 0x0080cbb0
bool sub_080cbb0(Worker* w) { return at<int>(w,4)==3; }

// @func 0x0080cbc0
bool sub_080cbc0(Worker* w, void* dst) {
    if (at<int>(w,12)!=2) return false;
    memcpy(dst, at<Byte*>(w,24)+0x588, at<uint32_t>(w,32)-size_t(0x588));
    return true;
}

// @func 0x0080cbf0
int sub_080cbf0(Worker* w) {
    return at<int>(w,12)==2 ? at<int>(w,16) : -1;
}

// @func 0x0080e4b0
int sub_080e4b0(Worker* w, bool flag) {
    saver(w)->Start(flag);
    // A failed step also ends the wait; the result is still the stored status [V js to the field_18 load].
    while (sub_0968bb0(saver(w)) >= 0 && !saver(w)->field_08)
        sub_0c823f0(1);
    return saver(w)->field_18;
}

// @func 0x0080e780
void sub_080e780(Worker*,const char* fmt,...) {
    // Q14: Declare the argument list before the formatting buffer to preserve stack layout.
    va_list ap;
    char text[512];
    va_start(ap,fmt);
    vsnprintf(text,sizeof text,fmt,ap);
    va_end(ap);
}

// @func 0x0080e830
int sub_080e830(Worker* w, bool flag) {
    loader(w)->Start(flag,!g_saveMgr.field_1a8);
    // A failed step also ends the wait; the result is still the stored status [V js to the field_18 load].
    while (sub_0967de0(loader(w)) >= 0 && !loader(w)->field_08)
        sub_0c823f0(1);
    return loader(w)->field_18;
}

// @func 0x0080eb90
void sub_080eb90(Worker* w) {
    g_saveMgr.sub_0809fd0(at<int>(w,4),at<int>(w,16));
}

// @func 0x0080ed40
void sub_080ed40(Worker*,int slot,const Story& s,char* dst,int size,bool backup) {
    const char* letters=slots(s);
    snprintf(dst,size,"%s/%s/autosave/%c.%s",sub_0809680(&g_1647420),
             (char*)&g_1647420 + 0x32c,letters[slot],backup?"save-backup":"save");
    dst[size-1]=0;
}

// @func 0x0080edf0
void sub_080edf0(Worker*,const char* fmt,...) {
    if (!SaveManager::s_options.field_01) return;
    va_list ap;
    char text[512];
    va_start(ap,fmt);
    vsnprintf(text,sizeof text,fmt,ap);
    va_end(ap);
}

// @func 0x0080f3a0
const char* sub_080f3a0(const Story& story) {
    switch (int(story.m_value)) {
    case -1: return "INVALID";
    case 0: return "MAIN";
    case 1: return "SPDLC1";
    default: return "???";
    }
}
struct Unk_SavePayload { Byte* data; uint32_t size; };

// @func 0x0080f550
bool sub_080f550(Unk_SavePayload* p) {
    if (p->size+0x24>=0x3a000) at<int>(p->data,0)=0xea83;
    else {
        size_t n=size_t(p->size)-8;
        int len=NetCryptAndSign(p->data+8,n);
        if (len<0) return false;
        at<int>(p->data+p->size,0x20)=len;
        at<int>(p->data,0)=0xea82;
    }
    return true;
}

// @func 0x0080f5b0
bool sub_080f5b0(Unk_SavePayload* p) {
    int tag=at<int>(p->data,0);
    if (tag!=0xea82 && tag!=0x157d) return true;
    // Signed length: a sign test, then an unsigned 32-bit bound [V 0x80f5da, 0x80f5df].
    int len=at<int>(p->data+p->size,0x20);
    if (len<0 || unsigned(len)>=0x3a000 || NetDecryptAndVerify(p->data+8,len)<0) return false;
    at<int>(p->data,0)=0xea83;
    return true;
}

// @func 0x0080f610
char* sub_080f610(Worker* w,char* dst,size_t size,unsigned slot,const Story& story) {
    if (slot>=11) { *dst=0; return nullptr; }
    const char* letters=slots(story);
    snprintf(dst,size,"%s%c",(char*)w+0x40,letters[(int)slot]);
    dst[size-1]=0;
    return dst;
}

// @func 0x0080f680
bool sub_080f680(Worker* w,const char* name) {
    int count=at<int>(w,0x53c);
    // Q14: Use this loop form to match the index and address calculation.
    for (ptrdiff_t i=0;i<count;++i)
        if (!strcasecmp((char*)w+0x298+32*i,name)) return true;
    return false;
}

// @func 0x0080f6e0
int sub_080f6e0(Worker* w,const char* name,const Story& story) {
    char dir[1024];
    for (int i=0;i<11;++i) {
        sub_080f610(w,dir,sizeof dir,i,story);
        if (!strcmp(name,dir)) return i;
    }
    return -1;
}
int sub_080f790(Worker*,Story);

// @func 0x0080f980
int sub_080f980(Worker* w,const Story& story,char* name) {
    memset(name,0,32);
    int i=sub_080f790(w,story);
    return i!=-1 && sub_080f610(w,name,32,i,story) ? 0 : int(0x809f0008);
}

// @func 0x00810080
int sub_0810080(Worker* w) { return at<Byte>(w,0xd7); }

// @func 0x008109a0
int sub_08109a0(Worker*) { return 0; }

// @func 0x008109b0
int sub_08109b0(Worker* w,uint32_t mask) {
    // All three callers of 80b1c0 pass -1 in ESI.
    return sub_08109d0(w,mask)+at<Byte>(w,0xd7);
}

// @func 0x008109d0
int sub_08109d0(Worker* w,uint32_t mask) {
    int count=0;
    for (int story=0;story<2;++story)
        if (mask & (1u<<story))
            for (int i=0;i<10;++i) count+=at<Byte>(w,0xcd+11*story+i);
    return count;
}
extern Story g_15206fc;

// @func 0x00810aa0
Story sub_0810aa0(Story story) {
    Story previous=g_15206fc;
    g_15206fc=story;
    return previous;
}

// @func 0x00810ac0
Story sub_0810ac0() { return g_15206fc; }
extern uint64_t g_1647af0;
extern uint64_t g_1647b00;

// @func 0x00810ad0
void sub_0810ad0() {
    g_1647abc.m_value=-1;
    g_1647ac0.m_value=0;
    g_1647ac4.m_value=1;
    __atomic_exchange_n(&g_1647af0,0,__ATOMIC_SEQ_CST);
    g_1647b00=0;
}

// @func 0x0080c170
const char* sub_080c170(int err) {
    switch (unsigned(err)) {
    case 0: return "SCE_OK";
    case 0x809f0000: return "SCE_SAVE_DATA_ERROR_PARAMETER";
    case 0x809f0001: return "SCE_SAVE_DATA_ERROR_NOT_INITIALIZED";
    case 0x809f0002: return "SCE_SAVE_DATA_ERROR_OUT_OF_MEMORY";
    case 0x809f0003: return "SCE_SAVE_DATA_ERROR_BUSY";
    case 0x809f0004: return "SCE_SAVE_DATA_ERROR_NOT_MOUNTED";
    case 0x809f0005: return "SCE_SAVE_DATA_ERROR_NO_PERMISSION";
    case 0x809f0006: return "SCE_SAVE_DATA_ERROR_FINGERPRINT_MISMATCH";
    case 0x809f0007: return "SCE_SAVE_DATA_ERROR_EXISTS";
    case 0x809f0008: return "SCE_SAVE_DATA_ERROR_NOT_FOUND";
    case 0x809f000a: return "SCE_SAVE_DATA_ERROR_NO_SPACE_FS";
    case 0x809f000b: return "SCE_SAVE_DATA_ERROR_INTERNAL";
    case 0x809f000c: return "SCE_SAVE_DATA_ERROR_MOUNT_FULL";
    case 0x809f000d: return "SCE_SAVE_DATA_ERROR_BAD_MOUNTED";
    case 0x809f000e: return "SCE_SAVE_DATA_ERROR_FILE_NOT_FOUND";
    case 0x809f000f: return "SCE_SAVE_DATA_ERROR_BROKEN";
    case 0x809f0011: return "SCE_SAVE_DATA_ERROR_INVALID_LOGIN_USER";
    case 0x80b80001: return "SCE_COMMON_DIALOG_ERROR_NOT_SYSTEM_INITIALIZED";
    case 0x80b80002: return "SCE_COMMON_DIALOG_ERROR_ALREADY_SYSTEM_INITIALIZED";
    case 0x80b80003: return "SCE_COMMON_DIALOG_ERROR_NOT_INITIALIZED";
    case 0x80b80004: return "SCE_COMMON_DIALOG_ERROR_ALREADY_INITIALIZED";
    case 0x80b80005: return "SCE_COMMON_DIALOG_ERROR_NOT_FINISHED";
    case 0x80b80006: return "SCE_COMMON_DIALOG_ERROR_INVALID_STATE";
    case 0x80b80007: return "SCE_COMMON_DIALOG_ERROR_RESULT_NONE";
    case 0x80b80008: return "SCE_COMMON_DIALOG_ERROR_BUSY";
    case 0x80b80009: return "SCE_COMMON_DIALOG_ERROR_OUT_OF_MEMORY";
    case 0x80b8000a: return "SCE_COMMON_DIALOG_ERROR_PARAM_INVALID";
    case 0x80b8000b: return "SCE_COMMON_DIALOG_ERROR_NOT_RUNNING";
    case 0x80b8000c: return "SCE_COMMON_DIALOG_ERROR_ALREADY_CLOSE";
    case 0x80b8000d: return "SCE_COMMON_DIALOG_ERROR_ARG_NULL";
    case 0x80b8000e: return "SCE_COMMON_DIALOG_ERROR_UNEXPECTED_FATAL";
    case 0x80b8000f: return "SCE_COMMON_DIALOG_ERROR_NOT_SUPPORTED";
    default:
        static char desc[64];
        snprintf(desc,sizeof desc,"%d (0x%08X)",err,unsigned(err));
        return desc;
    }
}

// @func 0x0080f790
int sub_080f790(Worker* w,Story story) {
    Byte inUse[11]={};
    sub_080edf0(w,"GetAvailableTaskDataId... isInUse[] = \n");
    for (int i=0;i<at<int>(w,0x538);++i) {
        int slot=sub_080f6e0(w,(char*)w+0x138+i*32,story);
        if (unsigned(slot)<11) ++inUse[slot];
    }
    for (int i=0;i<10;++i) if (!inUse[i]) return i;
    return -1;
}
int sub_0a4eb00(const char*);

// @func 0x0080f3c0
void sub_080f3c0(Worker* w,int slot,const Story& story) {
    if (SaveManager::s_options.field_04) return;
    for (int backup=0;backup<=1;++backup) {
        char path[256];
        sub_080ed40(w,slot,story,path,sizeof path,backup);
        int rc=sub_0a4eb00(path);
        if (rc>0) sub_080e780(w,"DeleteFromGameData failed: 0x%x: %s\n",rc,path);
        else sub_080e780(w,backup ? "DeleteFromGameData succeeded backup: %s\n" :
                                   "DeleteFromGameData succeeded: %s\n",path);
    }
}

// @func 0x00810930
void sub_0810930(Worker* w) {
    sub_080e780(w,"Saving done\n");
    int slot=at<int>(w,16);
    if (slot==10) {
        at<Byte>(w,0xd8+slot)=1;
        at<Byte>(w,0xcd+at<int>(w,16))=1;
    } else {
        auto storyIndex=static_cast<int64_t>(at<int>(w,8));
        reinterpret_cast<Byte*>(w)[0xcd+storyIndex*11+slot]=1;
    }
    Story story;
    story.m_value=at<int>(w,8);
    sub_080f3c0(w,at<int>(w,16),story);
}
#include "unk/net-tu1037.h"
#include "unk/text.h"
#include "unk/sce-net.h"
#include "../shared/corelib/system/platform/thread-ps4.h"
#include <stdlib.h>
extern "C" unsigned long _Stoul(const char*,char**,int);   // [V 0x80c5f5, 0x80c696]
extern "C" int sceUserServiceGetInitialUser(int32_t*);
extern Byte *g_1647ac8,*g_1647ad8,*g_1647ae0,*g_1647ae8;
extern int g_1647ad0;
extern bool g_1647ab9;
const char* sub_0997a20();
void* sub_0991aa0(const char*,const char*,const char*,char*,void*);
const char* sub_09a2f60(void*,uint32_t);

// @func 0x0080c6c0
void sub_080c6c0() {
    if (g_1647ac8) return;
    g_1647ac8=new Byte[0xa000];
    g_1647ad0=0;
    int index=at<int>(&g_1a89630,0x6ac);
    char path[256];
    snprintf(path,sizeof path,"%s/boot1/%s.PNG",(char*)g_1524a70.field_00+0x1998,
             at<int>(&g_1a89630,index*64+20)==8 ? "NEWSAVE0_08" : "NEWSAVE0");
    auto fs=g_1524a70.field_28;
    int fd=0;
    if (fs->sub_0a489b0(path,&fd,0,0)>0) {
        sub_080a440("SaveWorker::LoadNewIcon(): Failed to open new icon file \"%s\"\n",path);
        return;
    }
    Unk_FileStat stat;
    fs->sub_0a48b00(fd,&stat);
    int64_t got=0;
    if (uint64_t(stat.field_00)>=0xa000)
        sub_080a440("SaveWorker::LoadNewIcon(): New icon file size is too large (%i, max %i) %s\n",
                    int(stat.field_00),0xa000,path);
    else {
        g_1647ad0=stat.field_00;
        fs->sub_0a48c00(fd,g_1647ac8,stat.field_00,&got,0,0);
    }
    if (got!=stat.field_00) {
        memset(g_1647ac8,0,0xa000);
        g_1647ad0=0;
        sub_080a440("SaveWorker::LoadNewIcon(): Read file size is incorrect (%i, expected %i) %s\n",
                    int(got),int(stat.field_00),path);
    }
    fs->sub_0a48ab0(fd);
}

// @func 0x0080c360
void sub_080c360(Worker* w) {
    memset(w,0,16);
    at<int>(w,8)=at<int>(w,16)=-1;
    memset((Byte*)w+0x538,0,40);
    strncpy((char*)w+64,"SAVEDATA0",128);
    w->field_c4=1000000;
    memset((Byte*)w+0xcd,0,22);
    at<Byte>(w,56)=0;
    sceUserServiceGetInitialUser(&at<int>(w,52));
    loader(w)=new Unk_SaveSmLoad(w);
    saver(w)=new Unk_SaveSmSave(w);
    if (!g_1647ad8) {
        g_1647ad8=new Byte[0x74000]();
        g_1647ae0=g_1647ad8+0x3a000;
    }
    if (!g_1647ae8) g_1647ae8=new Byte[0x14000]();
    at<int>(w,32)=0x3a000;
    at<Byte*>(w,24)=g_1647ad8;
    if (!g_1647ac8) {
        sub_080c6c0();
        char path[256];
        snprintf(path,sizeof path,"%s/%s/autosave",sub_0809680(&g_1647420),(char*)&g_1647420+0x32c);
        sub_0a4ea40(path);
    }
    memset((Byte*)w+0x100,0,24);
    at<int>(w,0x120)=0;
    g_1647ab8=g_1647ab9=false;
    Unk_NpId id;
    if (sceNpGetNpId(at<int>(w,52),&id)) return;
    char path[256], key[48]={1};
    uint32_t progress=0;
    sprintf(path,"%s/campaign.config.txt.crypt",sub_0809680(&g_1647420));
    if (int(uintptr_t(sub_0991aa0(path,
        "http://t1.campaign.config.s3.amazonaws.com/campaign3.config.txt.crypt",
        sub_0997a20(),key,&progress)))<=0) return;
    auto config=(Unk_NetConfig::Config*)((Byte*)w+0xe8);
    Unk_AllocContext alloc={5};
    sub_09a2b20(config,path,&alloc);
    const char* value=sub_09a2f60(config,0xe6aceefc);
    if (value) at<int>(w,0x104)=_Stoul(value,nullptr,10);
    value=sub_09a2f60(config,0x8516dacd);
    if (!value || *value!='1') at<int>(w,0x104)=0;
    value=sub_09a2f60(config,0xe6b56490);
    g_1647ab8=value && *value=='1';
    value=sub_09a2f60(config,0xa1719b90);
    g_1647ab9=value && *value=='1';
    at<const char*>(w,0x110)=sub_09a2f60(config,0xcf0ad2c7);
    value=sub_09a2f60(config,0x7de9d65);
    at<int>(w,0x120)=value ? _Stoul(value,nullptr,10) : 0;
}
struct Unk_SaveInput {
    const void* data;
    const char *title,*subtitle,*detail,*name;
    int value;
    Byte flag;
};
// The story result is discarded without a destructor call (sret in TU836).
extern "C" void readStory(void*,void*) asm("_Z8GetStoryPv");

// @func 0x0080c880
bool sub_080c880(Worker* w,void* context,int kind,const Story& story,int slot,
                         unsigned size,const Unk_SaveInput* input) {
    if (at<int>(w,12)==1 || SaveManager::s_options.m_disable) return false;
    at<void*>(w,40)=context;
    at<int>(w,0)=at<int>(w,4)=kind;
    at<int>(w,8)=story.m_value;
    at<int>(w,16)=at<int>(w,20)=slot;
    at<unsigned>(w,32)=size+0x588;
    at<int>(w,48)=0;
    at<int>(w,12)=1;
    at<const char*>(w,0x118)=sub_0be50f0(&g_1a89460,0xe61c5d92);
    if (kind==1) {
        if (!input->data) return false;
        Byte* data=at<Byte*>(w,24);
        memcpy(data+0x588,input->data,size);
        char* header=(char*)data;
        if (!input->title) return false;
        strncpy(header+8,input->title,128);
        header[0x87]=0;
        if (!input->subtitle) return false;
        strncpy(header+0x88,input->subtitle,128);
        header[0x107]=0;
        if (!input->detail) return false;
        strncpy(header+0x108,input->detail,1024);
        header[0x507]=0;
        if (!input->name) return false;
        strncpy((char*)data+0x508,input->name,128);
        data[0x587]=0;
        at<Byte>(w,56)=input->flag;
        at<int>(w,60)=input->value;
        if (slot!=10) {
            alignas(16) Byte result[16];
            readStory(result,sub_080ca80(&at<Byte*>(w,24)));
        }
    }
    Unk_ThreadAttr attr={0x10000,700,~0u,0,"SaveWorker"};
    auto thread=CreateThread(&attr,sub_080cb30,nullptr);
    sub_0c82720(&thread);
    return true;
}
#include "unk/hash.h"
void sub_0c84ff0(uint32_t,int);
extern "C" int sceKernelSync();

// @func 0x0080eac0
void sub_080eac0(Worker*,const char* fmt,...) {
    // Q14: Declare the argument list before the formatting buffer to preserve stack layout.
    va_list ap;
    char text[512];
    va_start(ap,fmt);
    vsnprintf(text,sizeof text,fmt,ap);
    va_end(ap);
    sub_0c84ff0(25,1);
    sub_0c84ff0(25,0);
}

// @func 0x0080e2d0
bool sub_080e2d0(Worker* w,const char* operation,int error) {
    at<int>(w,48)=error;
    if (error) sub_080eac0(w,"Failed: %s (%s)\n",operation,sub_080c170(error));
    return error==0;
}

// @func 0x0080ebb0
void sub_080ebb0(Worker* w) {
    unsigned code=at<unsigned>(w,48);
    int state;
    switch (code-0x809f0000u) {
    case 0: case 2: case 11: state=10; break;
    case 10: state=11; break;
    case 8: state=12; break;
    case 6: case 15: case 17: state=13; break;
    default: return;
    }
    sub_080edf0(w,"Showing load error dialog: errorState=%d, err=%s(%d)...\n",state,sub_080c170(code),code);
    loader(w)->sub_0967dc0(state,code);
    while (sub_0967de0(loader(w))>=0 && !loader(w)->field_08) sub_0c823f0(1);
}

// @func 0x0080eeb0
void sub_080eeb0(Worker* w,unsigned error) {
    if (error!=0x809f000a) return;
    int code=at<int>(w,48);
    sub_080edf0(w,"Showing save error dialog: errorState=%d, err=%s(%d)...\n",11,sub_080c170(code),code);
    saver(w)->sub_0968b90(11,code);
    while (sub_0968bb0(saver(w))>=0 && !saver(w)->field_08) sub_0c823f0(1);
}

// @func 0x0080e510
bool sub_080e510(Worker* w,int slot,const Story& story,Byte* data,int size) {
    sub_080edf0(w,"WriteToGameData started...\n");
    for (int backup=0;backup<=1;++backup) {
        char path[256];
        sub_080ed40(w,slot,story,path,sizeof path,backup);
        sub_080edf0(w,"  writing file %s\n",path);
        auto fs=g_1524a70.field_28;
        int fd;
        int rc=fs->sub_0a489b0(path,&fd,0x241,0);
        if (rc>0) {
            sub_080eac0(w,"WriteToGameData open failed: 0x%x\n",rc);
            return false;
        }
        rc=fs->sub_0a48d30(fd,data,size,0);
        if (rc>0) {
            sub_080eac0(w,"WriteToGameData write failed: 0x%x\n",rc);
            fs->sub_0a48ab0(fd);
            return false;
        }
        rc=fs->sub_0a48ab0(fd);
        if (rc>0) {
            sub_080eac0(w,"WriteToGameData close failed: 0x%x\n",rc);
            return false;
        }
        sub_080edf0(w,"WriteToGameData: bufLen=%d\n",size);
        sub_080edf0(w,"  magic=%u crc32=%u title='%s'\n",at<unsigned>(data,0),at<unsigned>(data,4),data+8);
        sub_0c68740(data+0x588,size-0x588,0);
        if (SaveManager::s_options.field_05) {
            sub_080edf0(w,"---- CALLING sceKernelSync() ----\n");
            sceKernelSync();
        }
    }
    sub_080e780(w,"WriteToGameData %s\n","succeeded");
    return true;
}

// @func 0x0080f100
bool sub_080f100(Worker* w,bool backup,int slot,Story story,Byte* data,int size,
                         int* count,Unk_FileStat* stat) {
    sub_080edf0(w,"ReadFromGameDataRaw started... story = %s, backup = %s\n",
                sub_080f3a0(story),backup?"true":"false");
    if (count) *count=0;
    char path[256];
    sub_080ed40(w,slot,story,path,sizeof path,backup);
    sub_080edf0(w,"  reading file %s\n",path);
    auto fs=g_1524a70.field_28;
    int fd;
    int rc=fs->sub_0a489b0(path,&fd,0,0);
    if (rc>0) {
        sub_080eac0(w,"ReadFromGameDataRaw open failed: 0x%x\n",rc);
        return false;
    }
    if (stat) {
        sub_080edf0(w,"  statting file %s\n",path);
        rc=g_1743038.sub_0a48b00(fd,stat);
        if (rc>0) {
            sub_080eac0(w,"ReadFromGameDataRaw stat failed: 0x%x\n",rc);
            return false;
        }
    }
    int64_t got=0;
    rc=fs->sub_0a48c00(fd,data,size,&got,0,0);
    fs->sub_0a48ab0(fd);
    if (rc>0) {
        sub_080eac0(w,"ReadFromGameDataRaw read failed: 0x%x\n",rc);
        return false;
    }
    if (count) *count=got;
    sub_080edf0(w,"ReadFromGameDataRaw: bytesRead=%lld statSize=%d bufLen=%d statModTime=%lld\n",
                (long long)got,stat?int(stat->field_00):-1,size,stat?(long long)stat->field_10:-1LL);
    sub_080edf0(w,"  magic=%u crc32=%u title='%s'\n",at<unsigned>(data,0),at<unsigned>(data,4),data+8);
    if (got<0x588) {
        sub_080eac0(w,"ReadFromGameDataRaw failed: not enough bytes read\n");
        return false;
    }
    sub_080edf0(w,"ReadFromGameDataRaw succeeded.\n");
    return true;
}

// @func 0x0080e8a0
bool sub_080e8a0(Worker* w,int slot,const Story& story) {
    for (int i=0;i<2;++i) {
        alignas(16) Byte header[0x588]={};
        Unk_FileStat stat;
        int n;
        if (!sub_080f100(w,i,slot,story,header,sizeof header,&n,&stat)) {
            sub_080eac0(w,"  gamedata file in slot %d: ReadGameDataRaw(header) failed\n",i);
            continue;
        }
        if (n!=sizeof header) {
            sub_080eac0(w,"  gamedata file in slot %d: hdr size is too small: %u < %u\n",i,n,0x588);
            continue;
        }
        unsigned magic=at<unsigned>(header,0);
        if (magic!=0xea83 && magic!=0x157c) {
            sub_080eac0(w,"  gamedata file in slot %d has invalid magic number %u\n",i,magic);
            continue;
        }
        if (!sub_080f100(w,i,slot,story,g_1647ae0,0x3a000,&n,nullptr) ||
            sub_09b32f0() || unsigned(n)<=0x588) {
            sub_080eac0(w,"  gamedata file in slot %d: ReadGameDataRaw(body) failed\n",i);
            continue;
        }
        unsigned crc=at<unsigned>(header,4);
        if (magic==0xea83 && sub_0c68740(g_1647ae0+0x588,n-0x588,0)!=crc) {
            sub_080eac0(w,"  gamedata file in slot %d has invalid CRC %u\n",i,crc);
            continue;
        }
        memcpy(at<Byte*>(w,24),g_1647ae0,0x3a000);
        at<int>(w,32)=n;
        return true;
    }
    return false;
}
extern "C" {
int sceSaveDataInitialize3(void*);
int sceSysmoduleLoadModule(uint16_t);
int sceSaveDataMount2(const void*,void*);
int sceSaveDataUmount(void*);
int sceSaveDataDelete(const void*);
int sceSaveDataSetParam(void*,int,const void*,size_t);
int sceSaveDataSaveIcon(void*,const void*);
}
void SuspendPlayGo();
void UnsuspendPlayGo();

// @func 0x0080bce0
void sub_080bce0() {
    // TU838 declares void and ignores EAX (0 on success or 0xcf10000).
    int err=sceSaveDataInitialize3(nullptr);
    if (err<0) sub_080a440("sceSaveDataInitialize(): %s\n",sub_080c170(err));
    else if ((err=sceSysmoduleLoadModule(0xa0))<0)
        sub_080a440("sceSysmoduleLoadModule(SCE_SYSMODULE_SAVE_DATA_DIALOG) : %s\n",sub_080c170(err));
}

// @func 0x00810090
int sub_0810090(Worker* w,void* result,unsigned mode) {
    if (!(mode&1)) SuspendPlayGo();
    char* dir=(char*)w+0x540;
    alignas(32) Byte param[64]={};
    at<int>(param,0)=at<int>(w,52);
    at<char*>(param,8)=dir;
    at<uint64_t>(param,16)=96;
    at<unsigned>(param,24)=mode;
    memset(result,0,64);
    int rc=sceSaveDataMount2(param,result);
    if (!rc) {
        Story story;
        story.m_value=at<int>(w,8);
        at<int>(w,16)=at<int>(w,20)=sub_080f6e0(w,dir,story);
    } else if (SaveManager::s_options.field_02)
        sub_080edf0(w,"sceSaveDataMount() returned %s: dirName = %s\n",sub_080c170(rc),dir);
    return rc;
}

// @func 0x008103a0
void sub_08103a0(Worker* w,void* mount) {
    int rc=sceSaveDataUmount(mount);
    if (rc<0) sub_080eac0(w,"sceSaveDataUmount(): %s\n",sub_080c170(rc));
    UnsuspendPlayGo();
}

// @func 0x00810570
void sub_0810570(Worker* w,const char* dir,bool keepEntry) {
    int& count=at<int>(w,0x53c);
    char* names=(char*)w+0x298;
    for (int i=0;i<count;++i) {
        if (strcasecmp(names+i*32,dir)) continue;
        alignas(32) Byte param[64]={};
        at<int>(param,0)=at<int>(w,52);
        at<const char*>(param,16)=dir;
        sceSaveDataDelete(param);
        if (!keepEntry) {
            for (int j=i+1;j<count;++j) strncpy(names+(j-1)*32,names+j*32,31);
            --count;
        }
        break;
    }
}

// @func 0x00810680
int sub_0810680(Worker* w,void* mount) {
    char param[0x530]={};
    char* data=at<char*>(w,24);
    int slot=at<int>(w,16);
    const char* text=at<const char*>(w,0x118);
    snprintf(param,128,"%s",data+8);
    if (slot>9) snprintf(param+128,128,"%s",data+0x88);
    else if (text && at<int>(w,8)==g_1647ac4.m_value)
        snprintf(param+128,128,"%s %i %s",data+0x88,slot+1,text);
    else snprintf(param+128,128,"%s %i",data+0x88,slot+1);
    snprintf(param+256,1024,"%s",data+0x108);
    return sceSaveDataSetParam(mount,0,param,sizeof param);
}

// @func 0x008107b0
void sub_08107b0(Worker* w,void* mount) {
    sub_080edf0(w,"Writing ICON0...\n");
    const char* name=at<char*>(w,24)+0x508;
    if (const char* slash=strrchr(name,'/')) name=slash+1;
    char path[1024];
    snprintf(path,sizeof path,"%s/boot1/chapters/%s",(char*)g_1524a70.field_00+0x1998,name);
    int fd;
    auto fs=g_1524a70.field_28;
    if (fs->sub_0a489b0(path,&fd,0,0)>0) return;
    sub_080edf0(w,"Opened icon file: %s\n",path);
    Unk_FileStat stat;
    fs->sub_0a48b00(fd,&stat);
    if (uint64_t(stat.field_00)-1<0x14000) {
        int64_t got=0;
        fs->sub_0a48c00(fd,g_1647ae8,0x14000,&got,0,0);
    }
    fs->sub_0a48ab0(fd);
    sub_080edf0(w,"Icon file size: %u B\n",unsigned(stat.field_00));
    alignas(32) Byte param[0x38]={};
    at<Byte*>(param,0)=g_1647ae8;
    at<int64_t>(param,8)=at<int64_t>(param,16)=stat.field_00;
    sceSaveDataSaveIcon(mount,param);
}
extern Byte g_181a770[];
extern "C" int sceSaveDataDirNameSearch(const void*,void*);

// @func 0x0080fa30
void sub_080fa30(Worker* w,bool selectable) {
    alignas(32) Byte query[64]={},result[56]={};
    int& count=at<int>(w,0x53c);
    int& choices=at<int>(w,0x538);
    count=choices=0;
    char* dirs=(char*)w+0x298;
    at<char*>(result,8)=dirs;
    at<int>(result,16)=21;
    at<int>(query,0)=at<int>(w,52);
    at<int>(query,24)=3;
    at<int>(query,28)=1;
    sceSaveDataDirNameSearch(query,result);
    count=at<int>(result,0);
    sub_080edf0(w,"search success -- %d available save directories\n",count);
    for (int i=0;i<count;++i) sub_080edf0(w," [%u] %s\n",i,dirs+i*32);
    memset((Byte*)w+0xcd,0,22);
    Story story;
    for (int i=0;i<count;++i) {
        char* name=dirs+i*32;
        sub_080edf0(w,"considering %s\n",name);
        for (int k=0;k<2;++k) {
            story.m_value=k;
            int slot=sub_080f6e0(w,name,story);
            if (slot<0) continue;
            at<Byte>(w,0xcd+11*k+slot)=1;
            sub_080edf0(w,"  m_saveExistsOnDisk[%s][%i] = true\n",sub_080f3a0(story),slot);
            if (selectable && slot<10 && at<int>(w,8)==k) {
                memcpy((Byte*)w+0x138+32*choices,name,32);
                sub_080edf0(w,"  m_selectableDirNames[%i] = %s\n",choices++,name);
            }
        }
    }
    if (!at<Byte>(w,0xd7)) g_181a770[0x7e0]=1;
    if (!selectable && at<int>(w,16)==13) {
        story.m_value=at<int>(w,8);
        at<int>(w,16)=-1;
        for (int i=0;i<count;++i) {
            int slot=sub_080f6e0(w,dirs+32*i,story);
            if (unsigned(slot)<10) { at<int>(w,16)=slot; break; }
        }
    }
}
#include "unk/msg.h"
Unk_ProductConfig* sub_09b0ed0(Unk_GameIface*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ed0Ev");
int sub_0809230();
static void saveStats(Worker* w) {
    int& seq=at<int>(w,0x100);
    int interval=at<int>(w,0x104);
    const char* host=at<const char*>(w,0x110);
    int port=at<int>(w,0x120);
    if (interval<=0 || at<int>(w,16)<0 || !host || !port) return;
    Unk_NpId id;
    if (!seq && sceNpGetNpId(at<int>(w,52),&id)==0) {
        Unk_9a7fb0 socket;
        if (socket.sub_09a8900(host,port,"single-player-server"))
            sub_080e780(w,"Failed to connect to %s:%d\n",host,port);
        else {
            char text[0x590];
            auto sku=sub_09b0ed0(g_1524a70.field_00);
            sprintf(text,"stat %s task-%x %s %s\n",(char*)&id,at<int>(w,60),
                     (char*)sku,at<unsigned>(&g_179f820,12)>=720?"HD":"SD");
            int n=socket.sub_09a8f60(text,strlen(text));
            if (n>0) sub_080e780(w,"SinglePlayer Stats sent %i recv %i\n",n,socket.sub_09a8fb0(text));
            socket.sub_09a82f0();
        }
    }
    seq=(seq+1)%interval;
}
static void saveRequest(Worker* w,Story& story,int& slot,int& err) {
    if (slot==-1) { err=1; return; }
    Byte* data=at<Byte*>(w,24);
    at<unsigned>(data,4)=sub_0c68740(data+0x588,at<int>(w,32)-0x588,0);
    at<unsigned>(data,0)=0xea83;
    bool dialog=slot==12;
    if (dialog) sub_080e2d0(w,"save",sub_080e4b0(w,true));
    if (unsigned(err)==0x809f000a || err==1) return;
    bool written=sub_080e510(w,slot,story,at<Byte*>(w,24),at<int>(w,32));
    saveStats(w);
    if (!written || (!dialog && at<Byte>(w,56)))
        sub_080e2d0(w,"autosave",sub_080e4b0(w,false));
}
static void loadRequest(Worker* w,Story& story,int& slot,int& err) {
    bool dialog=slot==12;
    sub_080e2d0(w,dialog?"load":"autoload",sub_080e830(w,dialog));
    bool silent=!dialog && !err;
    if (slot!=-1 && err!=1 && sub_080e8a0(w,slot,story)) {
        err=0;
        at<int>(w,0)=1;
        sub_080e2d0(w,"autosave",sub_080e4b0(w,false));
    }
    if (!err && at<int>(at<Byte*>(w,24),0)!=0xea83) {
        sub_080eac0(w,"Autoload failed. Magic number doesn't match\n");
        err=int(0x809f000f);
    }
    if (unsigned(err)<2) return;
    if (g_saveMgr.field_1a8) {
        if (!silent || unsigned(err)!=0x809f0008) sub_080ebb0(w);
    } else if (unsigned(err)!=0x809f0008) sub_080eb90(w);
}
static int scanSaves(Worker* w,Story& story,int& slot,int& err,bool dump) {
    int done=0;
    bool full=false;
    for (int k=0;k<2;++k) {
        story.m_value=k;
        for (int i=0;i<11;++i) {
            if (!dump && sub_09b32f0()) break;
            char path[256];
            sub_080ed40(w,i,story,path,sizeof path,false);
            sub_080edf0(w,dump?"MODE_DUMP: checking %s\n":"MODE_SYNC: checking %s\n",path);
            auto fs=g_1524a70.field_28;
            bool exists=fs->sub_0a48010(path);
            if (!dump && !exists) {
                sub_080ed40(w,i,story,path,sizeof path,true);
                exists=fs->sub_0a48010(path);
            }
            if (exists) {
                sub_080edf0(w,"           exists! loading...\n");
                slot=i;
                int& size=at<int>(w,32);
                Byte*& buf=at<Byte*>(w,24);
                if (dump) {
                    for (int b=0;b<2;++b) {
                        alignas(16) Byte header[0x588]={};
                        if (!sub_080f100(w,b,slot,story,header,sizeof header,nullptr,nullptr)) continue;
                        unsigned tag=at<unsigned>(header,0);
                        if (tag!=0x157c && tag!=0xea83) {
                            sub_080eac0(w,"Save dump failed. Magic number doesn't match\n");
                            continue;
                        }
                        if (!sub_080f100(w,b,slot,story,buf,0x3a000,&size,nullptr) || !size) continue;
                        sub_080e780(w,"DUMPING save %i...\n",i);
                        if (!err) ++done;
                        alignas(16) Byte result[16];
                        readStory(result,sub_080ca80(&buf));
                        ScopedTempAllocator temp("",0,"");
                        SaveBuffer task(g_16473e0,0x39800);
                        sub_080cbc0(w,task.m_buffer);
                        sub_0809230(); // TU836 ignores both arguments.
                    }
                } else if (!sub_080e8a0(w,i,story)) {
                    sub_080eac0(w,"Sync failed. Magic number or CRC32 doesn't match\n");
                } else if (size) {
                    sub_080e780(w,"Syncing save %i...\n",i);
                    at<int>(w,0)=1;
                    sub_080e2d0(w,"autosave",sub_080e4b0(w,false));
                    if (unsigned(err)==0x809f000a) full=true;
                    else if (!err) {
                        uint32_t key=0;
                        SaveBuffer* task=*sub_080ca80(&buf);
                        if (task && task->GetValue(0xe498e69a,&key))
                            sub_080e780(w,"SYNC: task-subnode-fullname = '%s\n","");
                        ++done;
                    }
                }
            }
            err=0;
        }
    }
    if (full) {
        if (g_saveMgr.field_1a8) sub_080eeb0(w,0x809f000a);
        else sub_080eb90(w);
    }
    return done;
}

// @func 0x0080cc00
void sub_080cc00(Worker* w) {
    for (uint64_t spin=1;;++spin) {
        uint64_t expected=0;
        if (!__atomic_load_n(&g_1647af0,__ATOMIC_RELAXED) &&
            __atomic_compare_exchange_n(&g_1647af0,&expected,~uint64_t(0),false,
                                        __ATOMIC_SEQ_CST,__ATOMIC_RELAXED)) break;
        if (spin>10000) sub_0c823f0(1);
        __builtin_ia32_pause();
    }
    __builtin_ia32_lfence();
    int& slot=at<int>(w,16);
    Story& story=at<Story>(w,8);
    int& err=at<int>(w,48);
    int& status=at<int>(w,12);
    at<Byte>(w,0xe3)=slot!=12;
    if (slot==12 && sub_0810b10()) status=4;
    else {
        int count=0;
        switch (at<int>(w,0)) {
        case 1: saveRequest(w,story,slot,err); break;
        case 2: loadRequest(w,story,slot,err); break;
        case 3: count=scanSaves(w,story,slot,err,false); break;
        case 4: count=scanSaves(w,story,slot,err,true); break;
        case 5: sub_080eeb0(w,0x809f000a); err=0; break;
        }
        sub_0810b40();
        int mode=at<int>(w,4);
        at<int>(w,4)=0;
        story=g_1647abc;
        if (mode==3 || mode==4) sub_080e780(w,mode==3?"Synced %i saves\n":"DUMPED %i saves\n",count);
        if (mode>=3 && mode<=5) status=2;
        else if (err) status=err==1?3:4;
        else if (slot!=-1) status=2;
        else {
            sub_080eac0(w,"Failed (invalid final DataId)\n");
            status=4;
        }
    }
    UnsuspendPlayGo();
    __builtin_ia32_sfence();
    __atomic_exchange_n(&g_1647af0,0,__ATOMIC_SEQ_CST);
}
