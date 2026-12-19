// t1ps4/src/game/save/savedata.cpp
// TU 687, 0x06cbd70..0x06d0695, 32 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/game-save-data.h"

// Interface slots from shared/gamelib/save/ndsavedata.cpp. This implementation
// receives a pointer to a session whose first word is the SaveBuffer pointer.
static const char file687[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/save/savedata.cpp";
using Session687=SaveBuffer**;
using Chunk687=SaveBuffer::ChunkHeader;
using Log687=Unk_FileWriter_a4cd20;
// TU835's inferred names for the two shorts are reversed from their
// use here. The low half is the number of records, the high half the size.
static void header687(Session687 s,U32 key,U32 count,U16 size) {
    (*s)->WriteChunkHeader({U16(count),size,key});
}

// @func 0x006cbd70
const char* sub_06cbd70(U32 tag) {
    switch (tag) {
    case 100: return "kTaskListMinor";
    case 110: return "kTaskListMajor";
    case 120: return "kGameClockInfosMinor";
    case 130: return "kGameClockInfosMajor";
    case 140: return "kCheckpointMinor";
    case 150: return "kCheckpointMajor";
    case 160: return "kSerialSaveDataMinor";
    case 170: return "kSerialSaveDataMajor";
    case 180: return "kDeadBodiesMinor";
    case 190: return "kDeadBodiesMajor";
    case 200: return "kPlayerStatsMinor";
    case 210: return "kPlayerStatsMajor";
    case 220: return "kTreasureStatusJoel";
    case 230: return "kTreasureStatusEllie";
    case 240: return "kTrophyStatus";
    case 250: return "kTreasureStatusGlobal";
    case 260: return "kChapterCheckpoints";
    case 270: return "kStoreStatus";
    case 280: return "kMessageStatus";
    default: return "UNKNOWN_TAG";
    }
}
static bool read687(Session687 s,U32 tag,void* out,Log687* log,U32 bytes) {
    Chunk687 h;
    // Q14: Share the success return between a missing chunk and a successful read.
    if ((*s)->FindChunk(tag,&h)) {
        log->sub_0a4ce10("%s\n",sub_06cbd70(tag));
        if (!(*s)->Read(out,bytes)) return false;
    }
    return true;
}

// @func 0x006cde10
void sub_06cde10(void*,Session687 s,U32 tag,void* data) {
    header687(s,tag,1,0x3204);
    (*s)->Write(data,0x3204);
}

// @func 0x006cf470
bool sub_06cf470(void*,Session687 s,U32 major,void* data,Log687* log) {
    // Q14: Select the original tag first for version zero.
    return read687(s,major==0?100:110,data,log,0x3204);
}

// @func 0x006cde60
void sub_06cde60(void*,Session687 s,U32 tag,void* data) {
    header687(s,tag,1,0x238);
    (*s)->Write(data,0x238);
}

// @func 0x006d03b0
bool sub_06d03b0(void*,Session687 s,U32 major,void* data,Log687* log) {
    // Q14: Select the original tag first for version zero.
    return read687(s,major==0?120:130,data,log,0x238);
}

// @func 0x006cdeb0
void sub_06cdeb0(void*,Session687 s,U32 tag,void* data) {
    header687(s,tag,1,0x58e0);
    (*s)->Write(data,0x58e0);
}

// @func 0x006cdbf0
bool sub_06cdbf0(void*,Session687 s,U32 major,void* data,Log687* log) {
    // Q14: Select the original tag first for version zero.
    return read687(s,major==0?140:150,data,log,0x58e0);
}

// @func 0x006cdf00
void sub_06cdf00(void*,Session687 s,U32 tag,void* data) {
    header687(s,tag,1,0x4808);
    (*s)->Write(data,0x4808);
}

// @func 0x006d0440
bool sub_06d0440(void*,Session687 s,U32 major,void* data,Log687* log) {
    // Q14: Select the original tag first for version zero.
    return read687(s,major==0?160:170,data,log,0x4808);
}

// @func 0x006ce000
void sub_06ce000(void*,Session687 s,U32 tag,void* data) {
    header687(s,tag,1,0x2494);
    (*s)->Write(data,0x2494);
}

// @func 0x006cf5e0
bool sub_06cf5e0(void*,Session687 s,U32 major,void* data,Log687* log) {
    // Q14: Select the original tag first for version zero.
    return read687(s,major==0?200:210,data,log,0x2494);
}

// @func 0x006cdc80
void sub_06cdc80(void*,Session687 s) {
    U32 count=at<U8>(g_156a488,0x2e3d) && !sub_006ef60(g_156aed8,3)?160:180;
    header687(s,250,count,1);
    (*s)->Write(g_156abe0+0x16470,count);
}

// @func 0x006cf410
bool sub_06cf410(void*,Session687 s) {
    Chunk687 h;
    if (!(*s)->FindChunk(250,&h)) return true;
    return (*s)->Read(g_156abe0+0x16470,U32(h.m_count)*h.m_elemSize);
}

// @func 0x006cdd10
Unk_TaskNode* sub_06cdd10(void*,Session687,U32 create,const Unk_StoryId& story,I32 chapter,bool fallback) {
    if (create==0) {
        if (auto t=sub_0835960(g_164a780,false)) return t;
        if (!fallback) {
            puts("*** Could not determine the state of the game -- aborting this save to prevent corruption of the user's saved data.");
            return nullptr;
        }
        if (auto t=sub_0834370(g_164a780)) if (auto node=sub_08361d0(t,true)) return node;
        return sub_0646f50(story);
    } else if (create==1 || create==2) {
        return sub_0646f50(story);
    } else if (create==3) {
        Unk_ChapterCollector chapters;
        chapters.sub_0648b50(story);
        if (chapter>=0 && U32(chapter)<chapters.m_count) return chapters.m_groups[chapter].m_pFirst;
        return sub_0646f50(story);
    }
    return nullptr;
}

// @func 0x006cdf50
void sub_06cdf50(void*,Session687 s,U32 tag,U8* data) {
    RECON_ASSERT(at<I32>(data,0x2b20)<=10,"kMaxStoredBodies >= pBodyManagerState->m_numRecords",file687,"WriteDeadBodies",0x269);
    const U32 count=at<U32>(data,0x2b20);
    header687(s,tag,count,0x450);
    for (U32 i=0;i<count;++i) (*s)->Write(data+(U64)i*0x450,0x450);
}

// @func 0x006d04d0
bool sub_06d04d0(void*,Session687 s,U32 major,U8* out,Log687* log) {
    Chunk687 h;
    U32 key=major==0?180:190;
    if (!(*s)->FindChunk(key,&h)) return true;
    log->sub_0a4ce10("%s\n",sub_06cbd70(key));
    U32& count=at<U32>(out,0x2b20);
    count=h.m_elemSize;
    for (U32 i=0;i<count;++i) if (!(*s)->Read(out+0x450*(i<10?i:9),0x450)) return false;
    return true;
}

// Chapter checkpoints: one id and two 0x560-byte states per chapter [V 0x6ce0cd-0x6ce118, 0x6cf56a-0x6cf59b].
struct Checkpoints687 {
    U32 chapters[29];
    U32 pad_74[3];
    U8 states[29][2][0x560];   // 0x80
    U32 count;                 // 0x13840
};
static_assert(offsetof(Checkpoints687,states)==0x80 && offsetof(Checkpoints687,count)==0x13840,"chapter checkpoints");

// @func 0x006ce050
void WriteChapterCheckpoint(void*,Session687 s,U32 tag,U8* bytes) {
    auto* data=(const Checkpoints687*)bytes;
    RECON_ASSERT(data->count<=29,"ChapterCheckpoint::kChapterCount >= pChapters->m_numChapters",file687,"WriteChapterCheckpoint",0x27f);
    const U32 count=data->count;
    header687(s,tag,count,0xac4);
    for (U32 i=0;i<count;++i) {
        (*s)->Write(&data->chapters[i],4);
        (*s)->Write(data->states[i][0],0x560);
        (*s)->Write(data->states[i][1],0x560);
    }
}

// @func 0x006cf500
bool sub_06cf500(void*,Session687 s,U8* bytes,Log687* log) {
    auto* out=(Checkpoints687*)bytes;
    Chunk687 h;
    if (!(*s)->FindChunk(260,&h)) return true;
    log->sub_0a4ce10("%s\n",sub_06cbd70(260));
    out->count=h.m_elemSize;
    for (U32 i=0;i<out->count;++i) {
        if (!(*s)->Read(&out->chapters[i],4) || !(*s)->Read(out->states[i][0],0x560) ||
            !(*s)->Read(out->states[i][1],0x560)) return false;
    }
    return true;
}
static Unk_NdMessageManager* mgr687() { return at<Unk_NdMessageManager*>(&g_1524a70,0x78); }

// @func 0x006ce140
void sub_06ce140(void*,Session687 s,U32 tag) {
    U32 count=at<U32>(g_1677038,0x14);
    sub_0841540();
    header687(s,tag,count,12);
    for (U32 i=0;i<count;++i) {
        U32 id=0;
        Unk_NdMessage msg={};
        if (!sub_0844380(mgr687(),i,&msg,&id)) { id=0; msg.m_count=msg.m_flags=0; }
        (*s)->Write(&id,4);
        (*s)->Write(&msg.m_count,4);
        (*s)->Write(&msg.m_flags,4);
    }
}

// @func 0x006d05a0
bool sub_06d05a0(void*,Session687 s) {
    Chunk687 h;
    if (!(*s)->FindChunk(280,&h)) return true;
    sub_08441f0(mgr687(),true);
    for (U32 i=0;i<h.m_elemSize;++i) {
        U32 id;
        I32 count;
        U32 flags;
        if (!(*s)->Read(&id,4) || !(*s)->Read(&count,4) || !(*s)->Read(&flags,4)) return false;
        sub_08444c0(mgr687(),id,count,flags);
    }
    return true;
}

// @func 0x006ce2b0
void sub_06ce2b0(void*,Session687 s,U32 tag) {
    const U32 total=g_15686f0.sub_00313c0();
    header687(s,tag,g_15686f0.sub_0031420(),4);
    for (U32 i=0;i<total;++i) {
        if (g_15686f0.sub_0031640(i)) {
            // Q14: the buffer is read before the value is stored [V 0x6ce31e, 0x6ce329].
            SaveBuffer* buffer=*s;
            const U32 index=i;
            buffer->Write(&index,4);
        }
    }
}

// @func 0x006cf340
bool sub_06cf340(void*,Session687 s,Chunk687* h,Log687* log) {
    log->sub_0a4ce10("kTrophyStatus (%i)\n",h->m_elemSize);
    memset(g_15686f0.m_awarded,0,sizeof g_15686f0.m_awarded);
    for (I32 i=0;i<h->m_elemSize;++i) {
        I32 index;
        if (!(*s)->Read(&index,4)) return false;
        g_15686f0.sub_0031660(index);
        log->sub_0a4ce10("  %-20s\n","");
    }
    return true;
}

// @func 0x006cf670
bool sub_06cf670(void*,Session687,const Unk_SaveStoryId&) { return false; }

// @func 0x006cfa40
void sub_06cfa40(void*,Session687 s) {
    RECON_ASSERTF(false,nullptr,file687,"DisableNpTrophies",0x4f4,
                  "Save data cannot be from another user on PS4, yet we THINK it is!");
    (*s)->SetValue(0x18ea9cfb,0);
}

// @func 0x006cfab0
Unk_TaskNode* sub_06cfab0(void*,Session687 s) {
    U32 id=0;
    if (!(*s)->GetValue(0xe498e69a,&id)) return nullptr;
    if (GetStory(s).m_value==g_1647ac4.m_value) {
        U32 special=0;
        (*s)->GetValue(0x6b9bae78,&special);
        if (special) id=0xb6d276e2;
    }
    return sub_0835010(g_164a780,id);
}

// @func 0x006cfb40
Unk_SaveStoryId sub_06cfb40(void*,Session687 s) {
    Unk_SaveStoryId story=g_1647abc;
    U32 value=story.m_value;
    if ((*s)->GetValue(0x6ecc39d6,&value)) story.m_value=value;
    return story;
}

// @func 0x006d0680
void sub_06d0680(void*) {}

// @func 0x006d0690
void sub_06d0690(void* data) { operator delete(data); }

static void audio687(SaveBuffer::Value v) {
    I32 i=v.m_value;
    float f;
    memcpy(&f,&i,4);
    auto slider=[f](int index){ sub_070d480(&g_1622210,index,f); };
    auto angle=[](U8 n){return n>180?-1:int(n);};
    auto speaker=[&](int index){sub_070be20(&g_1622210,index,angle(i),angle(i>>8),angle(i>>16),0);};
    switch (v.m_key) {
    case 0xcc43f714: sub_070b1f0(&g_1622210,i); break;
    case 0xb5471b57: sub_070b2d0(&g_1622210,i); break;
    case 0x1fd2573c: sub_070b220(&g_1622210,i); break;
    case 0xbd1e1716: sub_070b290(&g_1622210,i); break;
    case 0x5a17db90: sub_070b2b0(&g_1622210,i); break;
    case 0x534a9d38: speaker(0); break;
    case 0x35d3590b: speaker(1); break;
    case 0xeec27b96: speaker(2); break;
    case 0x102d06e4: speaker(3); break;
    case 0x7fcd9c05: slider(1); break;
    case 0x81ae91b1: slider(0); slider(4); slider(14); break;
    case 0x85ee9c76: slider(13); break;
    case 0x05faa6e3: slider(2); break;
    case 0xd115525c: slider(3); slider(5); break;
    }
}

// @func 0x006cf680
bool sub_06cf680(void*,Session687 s) {
    if (!(*s)->IsValid()) return false;
    Unk_SaveLog log;
    if (at<U8>(g_156a488,0x2e95)) log.Open("savedata_audio.log");
    bool ok=true;
    for (U32 i=0;i<(*s)->m_header->m_numValues;++i) {
        SaveBuffer::Value v;
        if (!(*s)->Read(&v,8)) { ok=false; break; }
        float f;
        memcpy(&f,&v.m_value,4);
        log.m_writer.sub_0a4ce10("  0x%.8x %12i or %6.2f or 0x%.8x\n",v.m_key,v.m_value,f,v.m_value);
        audio687(v);
    }
    log.m_writer.sub_0a4cde0();
    return ok;
}
static void initBodies687(U8* bodies) {
    for (U32 j=0;j<10;++j) {
        auto body=bodies+0x450*j;
        at<Unk_Vec4>(body,0).m=_mm_set_ps(1,0,0,0);
        at<Unk_Vec4>(body,16).m=_mm_setzero_ps();
        body[0x420]=body[0x421]=0;
        memset(body+0x424,0,16);
        body[0x434]=sub_0062a30();
        body[0x435]=0;
        at<float>(body,28)=1;
        for (int i=0;i<32;++i) {
            at<Unk_Vec4>(body,32+32*i).m=_mm_setzero_ps();
            at<Unk_Vec4>(body,48+32*i).m=_mm_set_ps(1,0,0,0);
        }
    }
}

static bool restore687(void* self,Session687 s,Log687* log) {
    for (U32 i=0;i<2;++i) {
        alignas(16) U8 tasks[0x3204]={},clocks[0x238]={},checkpoint[0x58e0],stats[0x2494]={},bodies[0x2b30]={};
        if (!sub_06cf470(self,s,i,tasks,log) || !sub_06d03b0(self,s,i,clocks,log)) return false;
        sub_0650f30(checkpoint);
        if (!sub_06cdbf0(self,s,i,checkpoint,log)) return false;
        Unk_SerialSaveData serial;
        if (!sub_06d0440(self,s,i,&serial,log)) return false;
        initBodies687(bodies);
        if (!sub_06d04d0(self,s,i,bodies,log) || !sub_06cf5e0(self,s,i,stats,log)) return false;
        sub_0653820(i,checkpoint,&serial,bodies,clocks,tasks,stats);
    }
    alignas(16) U8 chapters[0x13850];
    sub_0650e80(chapters);
    if (!sub_06cf500(self,s,chapters,log)) return false;
    sub_0651ac0(chapters);
    return sub_06d05a0(self,s);
}
static bool loadNewGame687(void* self,Session687 s) {
    Unk_SaveLog log;
    if (at<U8>(g_156a488,0x2e95)) log.Open("savedata_read.log");
    auto cursor=(*s)->m_cur;
    for (U32 i=0;i<2;++i) {
        alignas(16) U8 checkpoint[0x58e0];
        sub_0650f30(checkpoint);
        if (!sub_06cdbf0(self,s,i,checkpoint,&log.m_writer)) {
            (*s)->m_cur=cursor;
            log.m_writer.sub_0a4cde0();
            return false;
        }
        sub_06538d0(i,checkpoint);
    }
    sub_06d06b0(&g_16107e8);
    log.m_writer.sub_0a4cde0();
    return true;
}

// @func 0x006cfb80
bool sub_06cfb80(void* self,Session687 s,bool extra) {
    sub_0775bf0(&g_1642b90);
    auto task=vf<Unk_TaskNode*>(self,0x40,s);
    if (!task) return false;
    U32 create=1;
    (*s)->GetValue(0x9a7bca16,&create);
    if (create==1 || create==2) {
        I32 times[2];
        sub_0653f60(times);
        for (I32 i=0;i<((Unk_NdFrameState*)g_156a480)->sub_09b3ec0();++i) {
            I32 slot=((Unk_NdFrameState*)g_156a480)->sub_09b3ed0(i);
            sub_0a74c90((Clock*)((U8*)g_156a480+0x48+slot*0x48));
        }
        bool ok=create!=2 || loadNewGame687(self,s);
        sub_0653f90(times);
        if (!ok) return false;
    } else {
        Unk_SaveLog log;
        if (at<U8>(g_156a488,0x2e95)) log.Open("savedata_read.log");
        auto cursor=(*s)->m_cur;
        bool ok=restore687(self,s,&log.m_writer);
        (*s)->m_cur=cursor;
        log.m_writer.sub_0a4cde0();
        if (!ok) return false;
    }
    U32 mode=create==1?2:3+extra;
    U32 id=sub_0653d80(0);
    U32 mainEnd=0,dlcEnd=0;
    (*s)->GetValue(0xeaccadce,&mainEnd);
    (*s)->GetValue(0x6b9bae78,&dlcEnd);
    if ((mainEnd && sub_0810ac0().m_value==g_1647ac0.m_value) ||
        (dlcEnd && sub_0810ac0().m_value==g_1647ac4.m_value)) {
        g_1590223=1;
        sub_030f880(g_158d680,sub_0646f90());
        sub_031be40(g_158d680+16,nullptr,true,0,~0u,0,0,0,1);
        sub_031bfc0(g_158d680+16);
    } else {
        I32 frames=0;
        sub_08368f0(task,id,mode,&frames,1);
    }
    return true;
}

U8 g_16107e0,g_16107e1;
struct Settings687 {
    I32 story=-1,chapter=0;
    U32 create=1,trophies=0,mainEnd=0,dlcEnd=0;
    bool seen34d8=false;
    void apply(U32 key,U32 value) {
        switch (key) {
        case 0x3e7fdcc8: at<U32>(g_156a488,0x2f30)=value; break;
        case 0xb1880ac6: at<U32>(g_156a488,0x33f0)=value; break;
        case 0x218dc76b: at<U32>(g_156a488,0x2ec0)=value; break;
        case 0x7337f79f: at<U32>(g_156a488,0x2ebc)=value; break;
        case 0x9c3c3c85: at<U32>(g_156a488,0x2ec8)=value; break;
        case 0xbd8e7796: at<U32>(g_156a488,0x34d0)=value; break;
        case 0x35aaa32a: at<U32>(g_156a488,0x2eb8)=value; break;
        case 0x04ea4379: at<U32>(g_156a488,0x2ec4)=value; break;
        case 0x7bb6fcea: at<U32>(g_156a488,0x3510)=value; break;
        case 0x907b8e2d: at<U32>(g_156a488,0x3508)=value; break;
        case 0x0663159d: at<U32>(g_156a488,0x34dc)=value; break;
        case 0xc15fff75: at<U32>(g_156a488,0x3518)=value; break;
        case 0x37ab373a: at<U32>(g_156a488,0x350c)=value; break;
        case 0xb0823807: at<U32>(g_156a488,0x2f4c)=value; break;
        case 0xdc96b2e4: at<U32>(g_156a488,0x2eb4)=value; break;
        case 0xe8bf2b93: at<U32>(g_156a488,0x2eb0)=value; break;
        case 0x992f8ee4: at<U32>(g_156a488,0x34d4)=value; break;
        case 0xc331ebb9: at<U32>(g_156a488,0x2f64)=value; break;
        case 0x5b5e8d28: at<U32>(g_156a488,0x2f34)=value; break;
        case 0xb5491771: at<U32>(g_156a488,0x33e8)=value; break;
        case 0x012c8676: at<U32>(g_156a488,0x2f38)=value; break;
        case 0x755e7f1d: at<U32>(g_156a488,0x33f8)=value; break;
        case 0x79840b8a: at<U32>(g_156a488,0x2f48)=value; break;
        case 0x05ed9bc1: at<U32>(g_156a488,0x2f40)=value; break;
        case 0xc1465d7c: at<U32>(g_156a488,0x33e0)=value; break;
        case 0xa3e1c5bd: at<U32>(g_156a488,0x34d8)=value; seen34d8=true; break;
        case 0xeaccadce: mainEnd=value; break;
        case 0x6b9bae78: dlcEnd=value; break;
        case 0x18ea9cfb: trophies=value; break;
        case 0x6ecc39d6: story=value; break;
        case 0x9a7bca16: create=value; break;
        case 0x10f97fc2: chapter=value; break;
        case 0x14becc7d: at<U32>(&g_15686f0,0x180)=value; break;
        case 0x1abac2d6: at<U32>(g_15ea780,0x20)=value; break;
        case 0x254d74d4: at<U32>(g_181dc20,0x140)=value; break;
        case 0xcf52d28f: at<U32>(g_181a770,0x7dc)=value; break;
        case 0x3c0cc1cc: at<U32>(g_181a770,0x7e4)=value; break;
        case 0x6fbff05f: at<U32>(g_181a770,0x7fc)=value; break;
        case 0x10cf10c1: at<U32>(g_181a770,0x404)=value; break;
        case 0xc41e58b3: at<U32>(g_181a770,0x3fc)=value; break;
        case 0x857c1e77: at<U32>(g_181a770,0x3f8)=value; break;
        case 0xb51e9055: g_15ffd10[0x1c5]=value!=0; break;
        case 0x49334346: g_1a89630.sub_0be9f40(1,value); break;
        case 0x302c1988: g_1a89630.sub_0be9f40(3,value); break;
        case 0x0344449b:
            g_1a89630.sub_0be9f40(2,g_1a89630.FindPlayGoAvailableLanguage(value));
            sub_0021b20();
            break;
        default: sub_04f4af0(g_15eed78,value,key); break;
        }
    }
};
static void requireTrophies687(const char* function,U32 line) {
    RECON_ASSERTF(at<U32>(g_156a488,0x34c8),"g_pGameInfo->m_enableNpTrophies",file687,function,line,
                  "Save data cannot be from another user on PS4, yet we THINK it is!");
}
static bool apply687(void* self,Session687 s,const Unk_SaveStoryId& story,Log687& log) {
    auto h=(*s)->m_header;
    log.sub_0a4ce10("Description\n%s\n",h->m_description);
    log.sub_0a4ce10("GlobalSettings (%i)\n",(*s)->m_header->m_numValues);
    Settings687 settings;
    for (U32 i=0;i<(*s)->m_header->m_numValues;++i) {
        SaveBuffer::Value v;
        if (!(*s)->Read(&v,8)) return false;
        float f;
        memcpy(&f,&v.m_value,4);
        log.sub_0a4ce10("  0x%.8X %12i or %6.2f\n",v.m_key,v.m_value,f);
        settings.apply(v.m_key,v.m_value);
    }
    sub_0b3cba0();
    U32 create=settings.create;
    if (!settings.seen34d8 && create==4) at<U32>(g_156a488,0x34d8)=0;
    if (SaveManager::s_options.field_01) sub_080a2b0("SaveDataImplementation::ApplyToGameState(createType = %d, story = %s)\n",create,sub_080f3a0(story));
    const char* fn="ApplyToGameState";
    if (create==4) g_181a770[0x7e0]=1;
    else {
        Unk_SaveStoryId saved;
        saved.m_value=settings.story;
        if (SaveManager::s_options.field_01) sub_080a2b0("  READ GLOBAL story-index = %s FROM SAVE BUFFER\n",sub_080f3a0(saved));
        RECON_ASSERTF(saved.m_value==g_1647abc.m_value || saved.m_value==story.m_value,
                      "savedStory == SaveWorker::STORY_INVALID || savedStory == story",file687,fn,0x360,
                      "Story type mismatch: saved=%s, requested=%s\n",sub_080f3a0(saved),sub_080f3a0(story));
        at<U32>(g_156a488,0x34c8)=settings.trophies;
        g_16107e0=settings.mainEnd==1;
        g_16107e1=settings.dlcEnd==1;
        requireTrophies687(fn,0x369);
    }
    sub_0b3a670(at<float>(g_181a770,0x3fc));
    sub_0021670();
    h=(*s)->m_header;
    for (U32 i=0;i<h->m_numChunks;++i) {
        Chunk687 chunk;
        if (!(*s)->Read(&chunk,8)) return false;
        if (chunk.m_key==240) {
            if (!sub_06cf340(self,s,&chunk,&log)) return false;
        } else if (chunk.m_key==270) {
            log.sub_0a4ce10("kStoreStatus\n");
            U32 store[14];
            if (!(*s)->Read(store,sizeof store)) return false;
            sub_00339a0(g_1518510,store);
        } else if (!(*s)->Skip(U32(chunk.m_elemSize)*chunk.m_count)) return false;
    }
    if (create==4) sub_06cf410(self,s);
    else {
        auto& id=(const Unk_StoryId&)story;
        switch (create) {
        case 0: {
            auto task=vf<Unk_TaskNode*>(self,0x40,s);
            if (task==sub_0646f50(id)) sub_06489a0(2,id,0);
            break;
        }
        case 1: case 2:
            at<U32>(g_156a488,0x3518)=0;
            sub_06489a0(create-1,id,0);
            break;
        case 3: sub_06489a0(2,id,settings.chapter); break;
        }
        requireTrophies687(fn,0x3ea);
        sub_080a2b0("SaveData::ApplyToGameState(): NpTrophies %s\n",at<U32>(g_156a488,0x34c8)?"ENABLED":"DISABLED");
        if (!create) sub_04f4880(g_15eed78);
        else at<U32>(g_156a488,0x2f30)=at<U32>(g_156a488,0x2f34);
        if (create!=1 && create!=2) {
            auto cursor=(*s)->m_cur;
            alignas(16) U8 tasks[0x3204]={},chapters[0x13850],stats[0x2494]={};
            if (sub_06cf470(self,s,1,tasks,&log)) sub_0650080(tasks,0);
            sub_0650e80(chapters);
            if (sub_06cf500(self,s,chapters,&log)) sub_0651ac0(chapters);
            if (sub_06cf5e0(self,s,1,stats,&log)) sub_064fda0(stats,3);
            (*s)->m_cur=cursor;
        }
    }
    sub_04f6990();
    return true;
}

// @func 0x006ce350
bool sub_06ce350(void* self,Session687 s,const Unk_SaveStoryId& story) {
    __builtin_ia32_rdtsc();
    sub_0bcc740();
    sub_00360c0(g_1518510);
    if (!(*s)->IsValid()) return false;
    Unk_SaveLog log;
    if (at<U8>(g_156a488,0x2e95)) log.Open("savedata_read.log");
    bool ok=apply687(self,s,story,log.m_writer);
    log.m_writer.sub_0a4cde0();
    return ok;
}

static void capacity687(U32 bytes,U32 capacity,U32 line) {
    RECON_ASSERTF(bytes<=capacity,"kMaxSaveSize <= kSaveBufferCapacity",file687,"CreateFromGameState",line,
                  "Save buffer is too small (required: %u B, available: %u B)",bytes,capacity);
}
static void description687(Session687 s) {
    sub_080a370("SaveData::CreateFromGameState(): Built description:\n----------\n%s\n----------\n",
                (*s)->m_header->m_description);
}
static void writeSettings687(Session687 s,U32 capacity,const Unk_SaveStoryId& story) {
    U32 count=sub_04f6c00(g_15eed78,true);
    capacity687(count*8+0x698,capacity,0xdd);
    auto value=[s](U32 k,U32 v){(*s)->WriteValue({k,v});};
    auto setting=[&](U32 k,U32 off){value(k,at<U32>(g_156a488,off));};
    value(0x857c1e77,at<U32>(g_181a770,0x3f8));
    value(0xc41e58b3,at<U32>(g_181a770,0x3fc));
    value(0x10cf10c1,at<U32>(g_181a770,0x404));
    value(0x1abac2d6,at<U32>(g_15ea780,0x20));
    setting(0xb5491771,0x33e8);
    setting(0xb1880ac6,0x33f0);
    setting(0xb0823807,0x2f4c);
    setting(0x79840b8a,0x2f48);
    setting(0x012c8676,0x2f38);
    setting(0x05ed9bc1,0x2f40);
    setting(0x755e7f1d,0x33f8);
    auto language=[](int off){return at<U32>(&g_1a89630,8+64*at<U32>(&g_1a89630,off));};
    value(0x49334346,language(0x6ac));
    value(0x302c1988,language(0x6b4));
    value(0x0344449b,language(0x6b0));
    const U32 levels[]={0x81ae91b1,0x7fcd9c05,0x05faa6e3,0xd115525c,0x85ee9c76};
    for (int i=0;i<5;++i) {
        float f=sub_070d4b0(&g_1622210,i==4?13:i);
        U32 bits;
        memcpy(&bits,&f,4);
        value(levels[i],bits);
    }
    const U32 angles[]={0x534a9d38,0x35d3590b,0xeec27b96,0x102d06e4};
    for (int i=0;i<4;++i) {
        I32 a=30,b=-1,c=-1;
        sub_070c080(&g_1622210,&a,&b,&c,i);
        auto pack=[](U32 n){return n>180?255u:n;};
        value(angles[i],pack(a)|(pack(b)<<8)|(pack(c)<<16));
    }
    value(0x254d74d4,at<U32>(g_181dc20,0x140));
    setting(0xe8bf2b93,0x2eb0);
    setting(0xdc96b2e4,0x2eb4);
    setting(0x35aaa32a,0x2eb8);
    setting(0x7337f79f,0x2ebc);
    setting(0x218dc76b,0x2ec0);
    setting(0x04ea4379,0x2ec4);
    setting(0xc629b5d0,0x2ec8); // The reader tests a different key (0x9c3c3c85).
    const U32 audio[]={0xcc43f714,0x1fd2573c,0xbd1e1716,0x5a17db90,0xb5471b57};
    for (int i=0;i<5;++i) value(audio[i],(at<U32>(&g_1622210,64)&1)?at<U32>(&g_1622210,0x90+i*4):0);
    setting(0x992f8ee4,0x34d4);
    setting(0xa3e1c5bd,0x34d8);
    setting(0x0663159d,0x34dc);
    setting(0xc1465d7c,0x33e0);
    setting(0x907b8e2d,0x3508);
    setting(0x37ab373a,0x350c);
    setting(0x7bb6fcea,0x3510);
    value(0x14becc7d,at<U32>(&g_15686f0,0x180));
    value(0x6fbff05f,at<U32>(g_181a770,0x7fc));
    setting(0xc331ebb9,0x2f64);
    value(0x3c0cc1cc,at<U32>(g_181a770,0x7e4));
    value(0xcf52d28f,at<U32>(g_181a770,0x7dc));
    for (U32 i=0;i<count;++i) {
        U32 id;
        I32 amount;
        sub_04f6e10(g_15eed78,true,i,&id,&amount);
        value(id,amount);
    }
    auto store=sub_0033970(g_1518510);
    header687(s,270,1,0x38);
    (*s)->Write(&store,0x38);
    for (I32 difficulty=5;difficulty>=0;--difficulty) {
        if (sub_00571c0(g_156a488,difficulty,1u<<(story.m_value&31))) {
            char text[128];
            sub_0be51e0(&g_1a89460,text,128,0x75b6c756,sub_03fda80(difficulty),nullptr,nullptr);
            (*s)->WriteToDescription("%s",text);
            break;
        }
    }
    sub_06cdc80(nullptr,s);
    description687(s);
}
static bool describe687(Session687 s,Unk_TaskNode* task,U32 create,const Unk_SaveStoryId& story,U32 plus) {
    if (vf<bool>(g_156a488,0x20)) return true;
    auto text=[](U32 id){return sub_0be50f0(&g_1a89460,id);};
    auto& flags=SaveManager::s_options.field_08;
    if (create==1 || create==2 || (flags&255)) {
        (*s)->WriteToDescription("%s",text(0xe9610985));
    } else if (create==3 || (flags&0xff00)) {
        auto chapter=sub_08361d0(task,true);
        if (!chapter) return false;
        (*s)->WriteToDescription("%s",text(at<U32>(chapter,16)));
        (*s)->WriteToDescription("\n");
        auto label=text(0x16dcf41e);
        (*s)->WriteToDescription("%s %s",label,plus?text(0x24ad61d7):"");
    } else {
        float progress=sub_0646ff0((const Unk_StoryId&)story);
        if (auto chapter=sub_08361d0(task,true)) {
            auto name=text((flags&0xff000000)?0xc385cce2:at<U32>(chapter,16));
            if (progress==1.f) name=text(0x4a0d5edc);
            (*s)->WriteToDescription("%s",name);
        } else (*s)->WriteToDescription("NO CHAPTER NAMES");
        (*s)->WriteToDescription("\n");
        (*s)->WriteToDescription("%d%% ",I32(progress*100.f+.5f));
        (*s)->WriteToDescription(text(0x95edeb64));
        if (plus || (flags&0xff0000)) {
            (*s)->WriteToDescription(" ");
            (*s)->WriteToDescription(text(0x24ad61d7));
        }
        char buffer[128];
        sub_0be54e0(&g_1a89460,buffer,128,0xee881715,U32(at<U32>(g_156a488,0x3518)/1000.f),true);
        (*s)->WriteToDescription(" (%s)",buffer);
        (*s)->WriteToDescription("\n");
        U32 treasures=at<U32>(g_156abe0,0x16440)+at<U32>(g_156abe0,0x16444);
        sub_0be5380(&g_1a89460,buffer,128,treasures==1?0xa4ae20f3:0x39df5e0c,treasures,0);
        (*s)->WriteToDescription(buffer);
    }
    return true;
}
static void saveCheckpoints687(void* self,Session687 s,Unk_TaskNode* task,U32 create,U8* newGame) {
    Unk_GameTaskMgrLock lock;
    void *checkpoint,*serial,*body,*clock,*tasks,*stats,*chapters;
    sub_0653740(&checkpoint,&serial,&body,&clock,&tasks,&stats,&chapters);
    if (create==3) sub_0652200(at<U32>(task,16));
    for (int i=0;i<2;++i) {
        sub_06cde10(self,s,100+10*i,(U8*)tasks+i*0x3204);
        sub_06cde60(self,s,120+10*i,(U8*)clock+i*0x238);
        sub_06cdeb0(self,s,140+10*i,create==2?newGame:(U8*)checkpoint+i*0x58e0);
        sub_06cdf00(self,s,160+10*i,(U8*)serial+i*0x4808);
        sub_06cdf50(self,s,180+10*i,(U8*)body+i*0x2b30);
        sub_06ce000(self,s,200+10*i,(U8*)stats+i*0x2494);
    }
    WriteChapterCheckpoint(self,s,260,(U8*)chapters);
    sub_06ce140(self,s,280);
    sub_06ce2b0(self,s,240);
}

// @func 0x006cbf20
I32 sub_06cbf20(void* self,Session687 s,U32 create,const Unk_SaveStoryId& story,I32 chapter,bool fallback) {
    __builtin_ia32_rdtsc();
    if (SaveManager::s_options.field_01)
        sub_080a370("SaveDataImplementation::CreateFromGameState(createType = %d, story = %s)... buf = 0x%p\n",
                    create,sub_080f3a0(story),*s);
    alignas(16) U8 newGame[0x58e0];
    sub_0650f30(newGame);
    if (create==2) {
        Unk_GameTaskMgrLock lock;
        auto src=g_saveMgr.sub_080b890();
        Unk_SaveLog log;
        if (at<U8>(g_156a488,0x2e95)) log.Open("savedata_createnewgameplus.log");
        auto cursor=(*src)->m_cur;
        if (!sub_06cdbf0(self,src,0,newGame,&log.m_writer)) {
            (*src)->m_cur=cursor;
            log.m_writer.sub_0a4cde0();
            return 2;
        }
        sub_0651140(newGame);
        log.m_writer.sub_0a4cde0();
    } else if (create==1) sub_06517a0();
    U32 capacity=(*s)->m_size;
    (*s)->Reset();
    (*s)->WriteValue({0x9a7bca16,create});
    if (create==4) {
        writeSettings687(s,capacity,story);
        (*s)->Finalize();
        return 0;
    }
    U32 n=at<U32>(g_1677038,0x14);
    U32 limit=sub_0841540();
    capacity687(0x386d8+12*(n>limit?n:limit)+4*g_15686f0.sub_00313c0(),capacity,0x16a);
    requireTrophies687("CreateFromGameState",0x16c);
    if (create==1) at<U32>(g_156a488,0x34c8)=1;
    U32 trophies=at<U32>(g_156a488,0x34c8);
    U32 plus=create==1?0:create==2?1:at<U32>(g_156a488,0x34d0);
    g_16107e0=sub_08333b0(sub_0834f10(g_164a780),"lab-movie-game-end");
    auto dlc=sub_0834ea0(g_164a780,0xd45f3154);
    g_16107e1=dlc && sub_08333b0(dlc,"mall-mal-qz-escape-roof-save-riley-igc");
    sub_080a2b0("SaveData::CreateFromGameState(): NpTrophies %s\n",trophies?"ENABLED":"DISABLED");
    auto task=sub_06cdd10(self,s,create,(const Unk_StoryId&)story,chapter,fallback);
    if (!task) return 1+fallback;
    U32 index=sub_0653cd0(task->m_kind,story);
    if (SaveManager::s_options.field_01) {
        sub_080a2b0("  WRITING GLOBAL story-index           = %s\n",sub_080f3a0(story));
        sub_080a2b0("  WRITING GLOBAL save-chapter-index    = %d\n",index);
        sub_080a2b0("  WRITING GLOBAL task-subnode-fullname = %s (%08X)\n","",task->m_id);
    }
    (*s)->WriteValue({0x10f97fc2,U32(chapter)});
    (*s)->WriteValue({0x6ecc39d6,U32(story.m_value)});
    (*s)->WriteValue({0xff11a279,index});
    (*s)->WriteValue({0xe498e69a,task->m_id});
    (*s)->WriteValue({0x18ea9cfb,trophies});
    (*s)->WriteValue({0xb51e9055,g_15ffd10[0x1c5]});
    (*s)->WriteValue({0x3e7fdcc8,at<U32>(g_156a488,0x2f30)});
    (*s)->WriteValue({0x5b5e8d28,at<U32>(g_156a488,0x2f34)});
    (*s)->WriteValue({0xbd8e7796,plus});
    (*s)->WriteValue({0xc15fff75,at<U32>(g_156a488,0x3518)});
    (*s)->WriteValue({0xeaccadce,g_16107e0});
    (*s)->WriteValue({0x6b9bae78,g_16107e1});
    if (!describe687(s,task,create,story,plus)) return 2;
    description687(s);
    saveCheckpoints687(self,s,task,create,newGame);
    (*s)->Finalize();
    return 0;
}
