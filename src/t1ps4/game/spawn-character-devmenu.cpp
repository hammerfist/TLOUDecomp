// TU 86. UI labels and update routine names from the debug memory assertions.
#include "unk/level.h"
#include "unk/dmenu.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"
#include "unk/assert.h"
#include <stdio.h>
#include <string.h>

bool sub_07a0260(const Unk_LevelMgr*,U32);
void sub_0a2b040(Unk_DMenuItem*,I32,I32);
extern U8 g_156cba0,g_181a770[];
// Only this TU touches these (rip-relative access, no GOT slot) [V 0x75db0, 0x76050, 0x76a10].
static U8 g_156cba2,g_156cba3,g_156cba4,g_156cba5;
extern I32 g_1519aac,g_1519ab0;
struct Unk_NetWeaponDef;
const Unk_NetWeaponDef* sub_06be9d0(U32);
struct Unk_MeshRes;
Unk_MeshRes* sub_09cb420(U32);
struct Unk_ScriptPointer;
extern Unk_ScriptPointer g_151a138;
void* sub_01b0e70(Unk_ScriptPointer*);
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
extern void* vt_147ca00[];

namespace spawn86 {
template<class T> T& at(const void* ptr,int offset) { return *(T*)((U8*)ptr+offset); }
struct Schema {
    char *name,*look;
    U32 id10,id14,id18,id1c,id20;
};
struct Row { char field[7][64]; };
struct Group { char key[64]; Schema** entries; U32 count; };
struct Mesh { const char* name; U64 unknown; };
struct MeshList { U32 count; Mesh* meshes; };
struct Entry { const char** label; U32 id; U8 pad[28]; MeshList* list; };
struct Table { U32 count; Entry* entries; };
static_assert(sizeof(Entry)==0x30,"DC entry");
static void begin(const char* function,int line)
{
    // The retail code reaches int 0x41 even when the handler is null.
    RECON_ASSERT_FAIL("Memory::IsDebugMemoryAvailable()",
        "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/spawn-character-devmenu.cpp",
        function,"",line);
    Unk_AllocContext context={8};
    PushAllocator(&context,"",0,"");
}
static void shortcuts()
{
    if (!at<U8>(g_156a488,0x2e3d))
        ReadShortcutFile((Unk_DMenuRoot*)g_156abf0,"cfg/devmenu_shortcut.cfg");
}
static Unk_DMenu* menu(const char* name)
{
    auto* m=(Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(m,name,0,0);
    return m;
}
static Unk_DMenuItem* item(size_t bytes=0xa0) { return (Unk_DMenuItem*)::operator new(bytes); }
static void linkMenu(Unk_DMenu* root,const char* name,Unk_DMenu* child,Unk_DMenuCallback fn=nullptr)
{
    auto* entry=item();
    sub_0a2cdc0(entry,name,child,fn,0);
    sub_0a2dcc0(root,entry);
}
static char* copy(const char* str) { return strcpy(new char[strlen(str)+1],str); }

static U32 loadRows(Row* rows)
{
    char path[256];
    auto* fs=g_1524a70.field_28;
    I32 fh=0;
    const int offsets[]={0x918,0x1598,0x1998};
    for (int offset:offsets) {
        snprintf(path,sizeof(path),offset==0x918?"%s/data/db/entdb/actorschema.csv":
                "%s/../main/charter2/actorschema.csv",(char*)g_1524a70.field_00+offset);
        fs->sub_0a489b0(path,&fh,0,0);
        if (fh) break;
    }
    if (!fh) return 0;
    Unk_FileStat stat;
    fs->sub_0a48b00(fh,&stat);
    size_t size=stat.field_00;
    // Extra terminator keeps a final line without CR/LF readable.
    char* data=new char[size+1];
    data[size]=0;
    fs->sub_0a48c00(fh,data,size,nullptr,0,0);
    fs->sub_0a48ab0(fh);
    auto** lines=new char*[512];
    U32 count=0;
    size_t i=0;
    while (i<size && count<512) {
        lines[count++]=data+i;
        while (i<size && data[i]!='\r' && data[i]!='\n') ++i;
        while (i<size && (data[i]=='\r'||data[i]=='\n')) data[i++]=0;
    }
    const int order[]={0,3,2,1,4,5,6};
    for (U32 r=0;r<count;r++) {
        const char* line=lines[r];
        size_t len=strlen(line),pos=0;
        for (int field:order) {
            for (int k=0;k<63 && pos<len && line[pos]!=',';k++)
                rows[r].field[field][k]=line[pos++];
            if (pos<len) ++pos;
        }
    }
    delete[] lines;
    delete[] data;
    return count;
}
}
using namespace spawn86;


// @func 0x00076e90
void sub_0076e90(Unk_DMenuItem* entry)
{
    at<void*>(entry,0)=vt_147ca00;
    if (Schema* data=at<Schema*>(entry,0xa0)) {
        delete[] data->name;
        delete[] data->look;
        delete data;
    }
    sub_0a28c60(entry);
}

// @func 0x00076e30
void sub_0076e30(Unk_DMenuItem* entry)
{
    sub_0076e90(entry);
    ::operator delete(entry);
}


// @func 0x00076be0
bool sub_0076be0(Unk_DMenuItem* entry,I32 msg)
{
    if (msg!=4) return false;
    auto* flag=(U8*)g_156a488+0x2e98;
    U8 enable=1;
    I32 duration=1500;
    *flag=1;
    sub_0bca420(0x2df7754c,flag,&enable,100,&duration,1.f);
    auto* data=at<Schema*>(entry,0xa0);
    U32 id=StringToStringId(data->look,true);
    Unk_AllocContext ctx={18};
    sub_0bbf120(id,&ctx);
    auto* look=(const Unk_Look*)sub_0bee120(id);
    if (look) sub_0bee140(look);
    U32 module=at<U32>(sub_01b0e70(&g_151a138),4);
    if (auto* ref=(const U32*)sub_0bc4d50(data->id18,module,nullptr)) {
        if (auto* def=sub_06be9d0(*ref)) {
            const char* path=at<const char*>(def,0x20);
            if (!sub_07a0260(g_1524a70.field_48,StringToStringId(path,true)))
                sub_07a05b0(g_1524a70.field_48,path,true);
        }
    }
    I32& seed=at<I32>(g_181a770,0x744);
    if (g_181a770[0x748]) ++seed;
    ResolvedLook resolved;
    sub_0bee310(&resolved,0xfdf39c3,seed<0?0:seed,id,look);
    auto* sets=(Unk_DcMap*)LookupPointerOrDefault(0xd6888d82,nullptr);
    auto* props=(Unk_DcMap*)LookupPointerOrDefault(0x6d97f76f,nullptr);
    if (!sets||!props) return true;
    struct Set { I32 count; U32* keys; };
    for (U32 i=0;i<resolved.m_numPropSets;i++) {
        auto* set=(Set*)sub_0bc4820(sets,resolved.propSets[i]);
        if (!set) continue;
        for (I32 j=0;j<set->count;j++) {
            auto** record=(void**)sub_0bc4820(props,set->keys[j]);
            if (!record||!*record) continue;
            const char* path=at<const char*>(*record,0x30);
            if (!sub_09cb420(StringToStringId(path,true)))
                sub_07a05b0(g_1524a70.field_48,path,true);
        }
    }
    return true;
}


// @func 0x00076050
void UpdateSchemaSpawnMenu(Unk_DMenu* root)
{
    begin("UpdateSchemaSpawnMenu",578);
    sub_0a2da80(root);
    Row* rows=new Row[512]();
    U32 n=loadRows(rows);
    // Size to the row count instead of assuming at most 128 groups of 256.
    Group* groups=new Group[n];
    U32 count=0;
    for (U32 i=0;i<n;i++) {
        auto& f=rows[i].field;
        if (strncmp(f[0],"npc-",4)) continue;
        char key[64]={};
        for (int j=0;f[0][j+4] && f[0][j+4]!='-';j++) key[j]=f[0][j+4];
        if (!key[0]) continue;
        auto* data=new Schema;
        data->id14=StringToStringId(f[3],true);
        data->id10=StringToStringId(f[1],true);
        data->id18=StringToStringId(f[4],true);
        data->id1c=StringToStringId(f[5],true);
        data->id20=StringToStringId(f[6],true);
        data->name=copy(f[0]);
        data->look=copy(f[2]);
        U32 g=0;
        while (g<count && strcmp(groups[g].key,key)) ++g;
        if (g==count) {
            strcpy(groups[g].key,key);
            groups[g].entries=new Schema*[n];
            groups[g].count=0;
            ++count;
        }
        groups[g].entries[groups[g].count++]=data;
    }
    for (U32 i=0;i<count;i++) {
        Group& g=groups[i];
        auto* child=menu(g.key);
        for (U32 j=0;j<g.count;j++) {
            auto* entry=item(0xa8);
            auto* data=g.entries[j];
            sub_0a2c830(entry,data->name,sub_0076be0,(U64)data,0);
            at<void*>(entry,0)=vt_147ca00;
            at<Schema*>(entry,0xa0)=data;
            sub_0a2dcc0(child,entry);
        }
        char label[64];
        snprintf(label,sizeof(label),"%s...\n",g.key);
        linkMenu(root,label,child);
        delete[] g.entries;
    }
    if (g_156cba4&1) shortcuts();
    g_156cba4=1;
    delete[] groups;
    delete[] rows;
    PopAllocator();
}

// @func 0x000769f0
static bool sub_00769f0(Unk_DMenuItem* entry,I32 msg)
{
    if (msg==4)
        if (auto* child=at<Unk_DMenu*>(entry,0x98)) UpdateSchemaSpawnMenu(child);
    return false;
}

// @func 0x00077060
bool sub_0077060(Unk_DMenuItem*,I32) { return false; }

// @func 0x00076ee0
void UpdateDCSpawnCharacterSubMenu(Unk_DMenu* root)
{
    begin("UpdateDCSpawnCharacterSubMenu",213);
    auto* table=(const Table*)LookupPointer(0x4c5f034f);
    if (table) {
        U32 id=StringToStringId(at<const char*>(root,0x28),true);
        for (U32 i=0;i<table->count;i++) {
            if (table->entries[i].id!=id) continue;
            sub_0a2da80(root);
            auto& list=table->entries[i].list;
            for (U32 j=0;j<list->count;j++) {
                auto* entry=item();
                sub_0a2c830(entry,list->meshes[j].name,sub_0077060,0,0);
                sub_0a2dcc0(root,entry);
            }
            PopAllocator();
            return;
        }
    }
    shortcuts();
    PopAllocator();
}

// @func 0x00077040
static bool sub_0077040(Unk_DMenuItem* entry,I32 msg)
{
    if (msg==4)
        if (auto* child=at<Unk_DMenu*>(entry,0x98)) UpdateDCSpawnCharacterSubMenu(child);
    return true;
}

// @func 0x00076a10
void UpdateDCSpawnMenu(Unk_DMenu* root)
{
    begin("UpdateDCSpawnMenu",259);
    sub_0a2da80(root);
    auto* table=(const Table*)LookupPointer(0x4c5f034f);
    if (table) {
        for (U32 i=0;i<table->count;i++) {
            auto& e=table->entries[i];
            if (e.list) {
                auto* child=menu(*e.label);
                UpdateDCSpawnCharacterSubMenu(child);
                char label[80];
                snprintf(label,sizeof(label),"%s...\n",*e.label);
                linkMenu(root,label,child,sub_0077040);
            } else {
                sub_0c84610(6);
                sub_0c84a70("DevSpawnCharacter - no list of meshes for %s\n",*e.label);
            }
        }
    }
    if (g_156cba5&1) shortcuts();
    g_156cba5=1;
    PopAllocator();
}

// @func 0x00076bc0
static bool sub_0076bc0(Unk_DMenuItem* entry,I32 msg)
{
    if (msg==4)
        if (auto* child=at<Unk_DMenu*>(entry,0x98)) UpdateDCSpawnMenu(child);
    return true;
}

// @func 0x00075db0
void sub_0075db0(Unk_DMenu* parent)
{
    auto* root=menu("Spawn Character");
    auto* schema=menu("Schema Spawn");
    UpdateSchemaSpawnMenu(schema);
    linkMenu(root,"Schema Spawn...",schema,sub_00769f0);
    auto* dc=menu("DC Spawn");
    UpdateDCSpawnMenu(dc);
    linkMenu(root,"DC Spawn...",dc,sub_0076bc0);
    auto* sep=item(0x90);
    sub_0a29510(sep);
    sub_0a2dcc0(root,sep);
    auto toggle=[&](const char* label,U8* value) {
        auto* it=item();
        sub_0a29930(it,label,sub_0a298a0,(U64)value,0);
        sub_0a2dcc0(root,it);
    };
    toggle("Spawn Unique Character",&g_156cba2);
    toggle("Force Unique Names",&g_156cba0);
    toggle("Spawn Characters Far Ahead",&g_156cba3);
    auto grid=[&](const char* label,I32* value) {
        auto* it=item(0xc8);
        sub_0a2ae00(it,label,sub_0a29e90,5,"%3d",value,0);
        sub_0a2b040(it,1,10);
        sub_0a2dcc0(root,it);
    };
    grid("Grid Size X",&g_1519aac);
    grid("Grid Size Z",&g_1519ab0);
    linkMenu(parent,"Spawn Character...",root);
}
