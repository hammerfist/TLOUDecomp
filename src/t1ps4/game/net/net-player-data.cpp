// TU 407. Profile blocks at 0xc8, 0x50f0 and 0xa118. Thread entry
// thunks at 0x3a61d0 and 0x3a6d90 select connect and publish respectively.
// Field descriptions are inferred from the data flow, not original symbols.
#include "unk/net-player-data.h"

#define PROFILE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-player-data.cpp"
using PlayerData = Unk_NetPlayerData;

static inline void profileLog()
{
    sub_0c84ff0(0x16,1);
    sub_0c84ff0(0x16,0);
}

// @func 0x003a59d0
void sub_03a59d0()
{
    g_15c1f80=g_15a3ca0;
    char path[256];
    sprintf(path,"%s/lan-profiles-%d/",sub_0809680(&g_1647420),21);
    sub_0a4ea40(path);
}

// @func 0x003a5a30
void sub_03a5a30(Unk_ProfileBlock* p)
{
    // Q14: Initialize all fields in one pass, including the trailing storage.
    *p = {21};
}

// @func 0x003a5a50
bool sub_03a5a50(Unk_ProfileBlock* p)
{
    I32 len=(I32)NetCryptAndSign(p->bytes,0x5000);
    if (len>=0) {
        p->length=len;
        return true;
    }
    profileLog();
    sub_03a5a30(p);
    return false;
}

// @func 0x003a5ac0
bool sub_03a5ac0(Unk_ProfileBlock* p)
{
    if (p->length) {
        if (NetDecryptAndVerify(p->bytes,p->length)>=0)
            return true;
        profileLog();
    }
    sub_03a5a30(p);
    return false;
}

// @func 0x003a5b40
void sub_03a5b40(PlayerData* p,bool slave)
{
    sub_03a5a30(&p->active);
    sub_03a5a30(&p->remote);
    sub_03a5a30(&p->lan);
    RECON_ASSERT(((uintptr_t)&p->thread&15)==0,"IsPointerAligned(this, kAlign16)",
                 "../../shared/src\\corelib/system/platform/thread.h","Thread",0x88);
    p->publishState=0;
    p->connectState=0;
    p->thread={};
    p->isSlave=slave;
    p->pending=0;
}

// @func 0x003a5c20
I32 sub_03a5c20(PlayerData* p,void* out)
{
    if (p->isSlave && !sub_0411e40(&g_1520050))
        return -1;
    memcpy(out,g_15dee08+0x38,36);
    return 0;
}

// @func 0x003a5c70
I32 sub_03a5c70(PlayerData* p,U64* out)
{
    if (p->isSlave) {
        if (!sub_0411e40(&g_1520050))
            return -1;
        *out=0;
    } else
        memcpy(out,g_15dee08+0x60,8);
    return 0;
}

// @func 0x003a5cc0
void sub_03a5cc0(PlayerData* p,bool slave)
{
    RECON_ASSERT(p->isSlave==slave,"m_isSlave == isSlave",PROFILE_FILE,"Init",0xa5);
}

// @func 0x003a5de0
void sub_03a5de0(PlayerData* p)
{
    while (sub_0c82090(&p->thread) || p->pending) {
        sceNpCheckCallback();
        sub_0c823f0(1);
    }
}

// @func 0x003a5d10
void sub_03a5d10(PlayerData* p)
{
    sub_03a5de0(p);
    p->publishState=0;
    p->connectState=0;
    p->thread={};
    sub_03a5a30(&p->active);
    sub_03a5a30(&p->lan);
    sub_03a5a30(&p->remote);
}

static inline I32 startProfileThread(PlayerData* p,Unk_ThreadEntry entry,const char* name)
{
    sub_03a5de0(p);
    Unk_ThreadAttr attr;
    attr.field_00=0x8000;
    attr.field_08=699;
    attr.m_cpuAffinity=~0u;
    attr.field_10=0;
    memcpy(attr.field_14,name,28);
    attr.field_14[28]=0;
    p->thread=CreateThread(&attr,entry,p);
    return sub_0c82090(&p->thread) ? 1 : 2;
}

// @func 0x003a5e30
void sub_03a5e30(void* data)
{
    auto* p=(PlayerData*)data;
    if (p->isSlave && !sub_0411e40(&g_1520050))
        return;
    if (p->connectState!=3) {
        p->publishState=2;
        return;
    }
    if (p->publishState==1) {
        p->pending=1;
        return;
    }
    p->pending=0;
    ++*(U32*)(p->active.bytes+0x3c8);
    auto* dst=g_15dee08[0x30] ? &p->lan : &p->remote;
    *dst=p->active;
    sub_03a5a50(dst);
    profileLog();
    p->publishState=startProfileThread(p,sub_03a6d90,"NetPlayerData Publish Thread");
}

// @func 0x003a6060
void sub_03a6060(PlayerData* p,bool publish)
{
    sub_03a5a30(&p->remote);
    sub_03a5a30(&p->lan);
    sub_03a5a30(&p->active);
    if (publish)
        sub_03a5e30(p);
    else
        p->publishState=p->connectState=0;
}

// @func 0x003a60f0
void sub_03a60f0(void* data)
{
    auto* p=(PlayerData*)data;
    if ((p->connectState|2)!=3)
        p->connectState=startProfileThread(p,sub_03a61d0,"NetPlayerData Connect Thread");
}

// @func 0x003a61d0
void* sub_03a61d0(void* p) { return sub_03a61e0(p); }

// @func 0x003a61e0
void* sub_03a61e0(void* data)
{
    auto* p=(PlayerData*)data;
    InitializeThreadAllocStack();
    profileLog();
    Unk_ProfileBlock* src=nullptr;
    I32 state=3;
    if (g_15dee08[0x30]) {
        if (sub_03a6850(p))
            src=&p->lan;
    } else {
        for (int i=0;i<5;++i) {
            if (sub_03a63e0(p)==0) {
                src=&p->remote;
                break;
            }
            profileLog();
            sub_0c823f0(10);
        }
        profileLog();
        if (!src)
            state=2;
    }
    profileLog();
    if (src)
        p->active=*src;
    p->connectState=state;
    FreeThreadAllocStack();
    sub_0c82720(&p->thread);
    sub_0c823c0(nullptr);
    return nullptr;
}

// The virtual call at +0x60 has an output buffer and signed result here.
// The shared declaration does not yet include this prototype.
static bool updateNetworkInfo()
{
    U8 info[0x88];
    using ReadInfo=I32(*)(Unk_1524870*,U8*);
    if ((*(ReadInfo**)g_1524870)[12](g_1524870,info)<0)
        return false;
    memcpy(g_15dee08+0x68,info,sizeof(info));
    return true;
}

// @func 0x003a63e0
I32 sub_03a63e0(PlayerData* p)
{
    profileLog();
    U64 account=0;
    if (sub_09a6df0(sub_03a5c70(p,&account))<0)
        return 2;
    char path[128];
    sprintf(path,"profiles/%llx/profile.%d",(unsigned long long)account,21);
    I32 size=0;
    for (int i=0;i<3;++i) {
        size=sub_0990510(g_1512a58+0x218,path,g_159bb70,0x8000);
        if (size>0)
            break;
        if (size<0) {
            if (size!=-404)
                return 2;
            sub_0c823f0(100);
        }
    }
    if (size>0) {
        I32 len=sub_098a040(g_159bb70,size,&p->remote,sizeof(p->remote));
        RECON_ASSERT(len==sizeof(p->remote),"len == sizeof(m_tusData)",PROFILE_FILE,"FetchS3Data",0x1a2);
    } else {
        char npId[36];
        if (sub_09a6df0(sub_03a5c20(p,npId))<0)
            return 2;
        sprintf(path,"profiles/%s/profile-ps4.%d",npId,21);
        bool updated=false;
        for (int i=0;i<3;++i) {
            size=sub_0990510(g_1512a58+0x218,path,g_159bb70,0x8000);
            if (size>0)
                break;
            if (size<0) {
                if (!updated && size==-403)
                    updated=updateNetworkInfo();
                sub_0c823f0(100);
            }
        }
        if (size<=0) {
            sub_03a5a30(&p->remote);
            return 0;
        }
        I32 len=sub_098a040(g_159bb70,size,&p->remote,sizeof(p->remote));
        RECON_ASSERT(len==sizeof(p->remote),"len == sizeof(m_tusData)",PROFILE_FILE,"FetchS3Data",0x1c2);
    }
    if (p->remote.version==21)
        sub_03a5ac0(&p->remote);
    else {
        profileLog();
        sub_03a5a30(&p->remote);
    }
    return 0;
}

// @func 0x003a6850
bool sub_03a6850(PlayerData* p)
{
    profileLog();
    char path[256];
    if (!sub_03a69a0(p,path,sizeof(path)))
        return false;
    if (sub_037d970(path,&p->lan,sizeof(p->lan)) < -1)
        return false;
    if (p->lan.length) {
        if (NetDecryptAndVerify(p->lan.bytes,p->lan.length)>=0 && p->lan.version==21)
            return true;
        profileLog();
    }
    sub_03a5a30(&p->lan);
    return false;
}

// @func 0x003a69a0
bool sub_03a69a0(PlayerData* p,char* path,I32 capacity)
{
    char npId[36];
    if (sub_03a5c20(p,npId)<0)
        return false;
    snprintf(path,capacity,"%s/lan-profiles-%d/%s",sub_0809680(&g_1647420),21,npId);
    path[capacity-1]=0;
    return true;
}

// @func 0x003a6a30
I32 sub_03a6a30() { return 0; }

// @func 0x003a6a40
bool sub_03a6a40(PlayerData* p)
{
    profileLog();
    char npId[36];
    if (sub_09a6df0(sub_03a5c20(p,npId))<0)
        return true;
    char path[128];
    sprintf(path,"profiles/%s/profile.%d",npId,21);
    const char* bucket=((U8*)g_1524a70.field_00)[0x2e3d] ? "t1.final.prod" : "t1.final.dev";
    return sub_0990510(bucket,path,g_159bb70,0x8000)>0;
}

// @func 0x003a6b80
bool sub_03a6b80(PlayerData* p)
{
    U64 account=0;
    if (sub_09a6df0(sub_03a5c70(p,&account))<0)
        return false;
    char path[128];
    sprintf(path,"profiles/%llx/profile.%d",(unsigned long long)account,21);
    bool updated=false;
    for (int i=0;i<9;++i) {
        Unk_AllocContext ctx={20};
        PushAllocator(&ctx,"",0,"");
        Unk_AllocContext scratch={20};
        void* work=sub_0c812c0(0x20000,&scratch,8);
        I32 len=sub_098a2f0(&p->remote,sizeof(p->remote),g_159bb70,0x8000,work);
        if (work)
            ::operator delete[](work);
        I32 result=sub_09900f0(g_1512a58+0x218,path,g_159bb70,len);
        if (result > -2) {
            PopAllocator();
            break;
        }
        // 0x3a6cdc compares the encoder's result in r12d.
        if (!updated && len==-403)
            updated=updateNetworkInfo();
        PopAllocator();
    }
    // Both the success and retry-exhaustion paths reach 0x3a6d71.
    return true;
}

// @func 0x003a6d90
void* sub_03a6d90(void* p) { return sub_03a6dc0(p); }

// @func 0x003a6da0
void sub_03a6da0(PlayerData* p)
{
    if (p->pending && p->publishState!=1)
        sub_03a5e30(p);
}

// @func 0x003a6dc0
void* sub_03a6dc0(void* data)
{
    auto* p=(PlayerData*)data;
    InitializeThreadAllocStack();
    bool remote=true,lan=true;
    if (!g_15dee08[0x30])
        remote=sub_03a6b80(p);
    if (g_15dee08[0x30])
        lan=sub_03a6e60(p);
    profileLog();
    p->publishState=remote && lan ? 0 : 2;
    FreeThreadAllocStack();
    sub_0c82720(&p->thread);
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x003a6e60
bool sub_03a6e60(PlayerData* p)
{
    char path[256];
    if (!sub_03a69a0(p,path,sizeof(path)))
        return false;
    I32 handle;
    if (g_1743038.sub_0a489b0(path,&handle,0x241,0)>0)
        return false;
    bool ok=g_1743038.sub_0a48d30(handle,&p->lan,sizeof(p->lan),0)<=0;
    g_1743038.sub_0a48ab0(handle);
    return ok;
}

// @func 0x003a6f50
void* sub_03a6f50(void* data)
{
    auto* p=(PlayerData*)data;
    if (p->connectState==3 && !g_15dee08[0x32] && !g_1524870->vf_38()) {
        sub_03a5a30(&p->active);
        p->connectState=2;
        profileLog();
    }
    return &p->active;
}

static inline U8* profileBytes(void* data)
{
    return ((Unk_ProfileBlock*)sub_03a6f50(data))->bytes;
}

// @func 0x003a6fe0
void* sub_03a6fe0(void* data) { return profileBytes(data)+0x7e0; }

// @func 0x003a7070
void sub_03a7070(void* data,const void* source)
{
    memcpy(sub_03a6fe0(data),source,32);
}

// @func 0x003a7100
U32 sub_03a7100(PlayerData* p,I32 name,I32 num)
{
    if (num<0) {
        if (g_15c1f8c[p->isSlave])
            return 0;
        num=g_15c1f88[p->isSlave];
    }
    RECON_ASSERT((U32)num<6,"loadoutNum >= 0 && loadoutNum < kNumCustomLoadoutsPerMode",
                 PROFILE_FILE,"GetLoadoutData",0x2dd);
    I32 index=(I32)(num*14u+name);
    return ((U32*)profileBytes(p))[index];
}

// @func 0x003a7200
I32 sub_03a7200() { return 0; }

// @func 0x003a7210
void sub_03a7210(PlayerData* p,I32 name,U32 value,I32 num)
{
    RECON_ASSERT((U32)name<14,"dataName >= 0 && dataName < kLoadoutSize",
                 PROFILE_FILE,"SetLoadoutData",0x2ed);
    if (num<0) {
        if (g_15c1f8c[p->isSlave])
            return;
        num=g_15c1f88[p->isSlave];
    }
    RECON_ASSERT((U32)num<6,"loadoutNum >= 0 && loadoutNum < kNumCustomLoadoutsPerMode",
                 PROFILE_FILE,"SetLoadoutData",0x2f7);
    I32 index=(I32)(num*14u+name);
    ((U32*)profileBytes(p))[index]=value;
}

// @func 0x003a7350
void* sub_03a7350() { return g_15c1f80; }

// @func 0x003a7360
void sub_03a7360(PlayerData* p) { sub_03a6060(p,true); }

// @func 0x003a73d0
I32 sub_03a73d0() { return 8; }

// @func 0x003a73e0
U32 sub_03a73e0(U32 id)
{
    for (U32 i=1;i<8;++i)
        if (g_15a3b80[i]==id)
            return i;
    return 0;
}

// @func 0x003a7440
U32 sub_03a7440(U32 i) { return g_15a3b80[i]; }

// @func 0x003a7450
void sub_03a7450(PlayerData* p,U32 index,U32 amount)
{
    if (sub_0418450(g_15dee08))
        ((U32*)profileBytes(p))[index+0xf3]+=amount;
}

// @func 0x003a7500
void sub_03a7500(PlayerData* p,U32 index,U32 amount)
{
    if (sub_0418450(g_15dee08))
        ((U32*)profileBytes(p))[index+0x143]+=amount;
}

// 0x3a76a1 vcvtsi2ss merges the unused upper lanes from xmm0. Only the
// converted low lane feeds the scalar division, so there is no SSE argument.
// @func 0x003a75b0
float sub_03a75b0(PlayerData* p,U32 id)
{
    U32 i=sub_03a73e0(id);
    float num=(float)((I32*)profileBytes(p))[i+0x143];
    return num/(float)((I32*)profileBytes(p))[i+0xf3];
}

// @func 0x003a7750
U32 sub_03a7750(PlayerData* p,U32 i)
{
    return (profileBytes(p)+0x804)[i];
}

// @func 0x003a77e0
void sub_03a77e0(PlayerData* p,U32 i,U32 mask)
{
    (profileBytes(p)+0x804)[i]|=mask;
}

// @func 0x003a7880
void sub_03a7880(PlayerData* p)
{
    // Each store rechecks the current network state.
    for (int i=0;i<4;++i)
        ((U32*)(profileBytes(p)+0x804))[i]=0;
}

// @func 0x003a7a60
U32 sub_03a7a60(PlayerData* p,U32 id)
{
    auto* entries=(U32*)(profileBytes(p)+0x1c4);
    for (int i=0;i<32;++i)
        if (entries[2*i]==id)
            return entries[2*i+1];
    return 0;
}

// @func 0x003a7b10
void sub_03a7b10(PlayerData* p,U32 id,U32 value)
{
    auto* entries=(U32*)(profileBytes(p)+0x1c4);
    for (int i=0;i<32;++i)
        if (entries[2*i]==id) {
            entries[2*i+1]=value;
            return;
        }
    for (int i=0;i<32;++i)
        if (entries[2*i]==0) {
            entries[2*i]=id;
            entries[2*i+1]=value;
            return;
        }
}

// @func 0x003a7c10
void sub_03a7c10(PlayerData* p,I32 i,const U64* id)
{
    U64 value=*id;
    // Q14: the 32-bit word index is sign-extended before the profile call, as in the original.
    I64 word=(I32)(2u*i+0x28d);
    memcpy(profileBytes(p)+4*word,&value,8);
}

// @func 0x003a7cb0
void sub_03a7cb0(PlayerData* p,I32 base,I32 i,U64 value)
{
    // Q14: the 32-bit word index is sign-extended before the profile call, as in the original.
    I64 word=(I32)(base+2u*i);
    memcpy(profileBytes(p)+4*word,&value,8);
}

// @func 0x003a7f60
U64 sub_03a7f60(void* p,I32 base,I32 i)
{
    // Q14: the 32-bit word index is sign-extended before the profile call, as in the original.
    I64 word=(I32)(base+2u*i);
    U64 value;
    memcpy(&value,profileBytes(p)+4*word,8);
    return value;
}

// @func 0x003a7d50
const char* sub_03a7d50(void*,int index)
{
    if (index<0)
        return "";
    U64 id=sub_03a7f60(g_15c1f80,0x28d,index);
    for (I32 i=0;i<g_16e45e0.m_numFriends;++i)
        if (g_16e45e0.sub_098b030(i)->m_id==id)
            return g_16e45e0.sub_098b030(i)->m_name;

    struct NameTable { U32 count; const U32* ids; };
    auto* first=(const NameTable*)sub_0bc4d50(0x86d55e98,0x4240ef2e,nullptr);
    auto* last=(const NameTable*)sub_0bc4d50(0xe51b3086,0x4240ef2e,nullptr);
    RECON_ASSERT(first,"pFirstNames",PROFILE_FILE,"GetClanMemberName",0x3a7);
    RECON_ASSERT(last,"pLastNames",PROFILE_FILE,"GetClanMemberName",0x3a8);
    U32 a=first->ids[(I32)((U32)id%first->count)];
    U32 b=last->ids[(I32)((U32)(id>>32)%last->count)];
    const char* given=sub_0be50f0(&g_1a89460,a);
    const char* family=sub_0be50f0(&g_1a89460,b);
    sprintf(g_15a3ba0,"%s %s",given,family);
    return g_15a3ba0;
}

// @func 0x003a7ff0
void sub_03a7ff0()
{
    g_159bb60=0;
    sub_03a5b40(&g_15a3ca0[0],false);
    sub_03a5b40(&g_15a3ca0[1],true);
    g_15c1f8c[0]=0;
    g_15c1f98[0]=0;
    g_15c1f8c[1]=0;
    g_15c1f98[1]=0;
    static const U32 ids[8]={0x53abd06f,0xa9ac2d27,0x0b8bd6d6,0x3d2f108b,
                             0x9c766ee3,0x7fe77949,0x5b7cfee6,0x702b5d67};
    memcpy(g_15a3b80,ids,sizeof(ids));
}
