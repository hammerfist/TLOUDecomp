// Original path absent. game/anim from string-content
// TU 311, 0x0277280..0x0277991, 13 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-table-game.h"

struct Table311 {
    U32 id,count;
    struct Record { U8 data[24]; } *entries;
};
static Table311*& effects311(Unk_9f99e0_Entry* entry) {return at<Table311*>(entry,0x48);}

// @func 0x00277310
void sub_0277310(Table311* table,U32 character) {
    if (!table) return;
    // Q14: Promote the index before comparing it to the count.
    for (U32 i=0;size_t(i)<table->count;++i) {
        auto row=table->entries+i;
        if (sub_0a0c2a0(row)==0x9f893922) {
            if (auto tag=sub_0a0c330(row,0x89e96364)) sub_0021a90(sub_09d4640(tag),character,3);
        } else if (sub_0a0c2a0(row)==0x64e30aa2) {
            if (auto tag=sub_0a0c330(row,0x89e96364)) sub_0017b10(g_1565d90,sub_09d4640(tag));
        }
    }
}

// @func 0x00277280
void sub_0277280(void*,Unk_9f99e0_Entry* entry) {
    if (!entry) return;
    auto table=effects311(entry);
    if (table) {
        sub_0277310(table,0);
        for (U32 i=0;i<table->count;++i) if (sub_0a0c410(table->entries+i)>=4096) {
            table=nullptr;
            break;
        }
    }
    effects311(entry)=table;
}

// @func 0x00277400
void sub_0277400(void* p) { at<void*>(p,0x18)=nullptr; }

// @func 0x00277410
void sub_0277410(void*) {}
static Unk_9f99e0_Entry* checked311(Unk_AnimArtGroupEntry& item,U32 id) {
    if (!item.m_ppItem) return nullptr;
    auto entry=*item.m_ppItem;
    if (strcmp((const char*)entry->m_pHeader,"ANIM") || entry->m_skelId!=id || !entry->field_28 || !effects311(entry)) return nullptr;
    return entry;
}

// @func 0x00277490
void sub_0277490(void*,Unk_AnimArtGroup* group,U32 id) {
    for (I32 i=0;i<group->m_numEntries;++i) if (auto entry=checked311(group->m_pEntries[i],id)) {
        auto clip=entry->field_28;
        float last=(at<U16>(clip,0x22)-1.f)*(30*at<float>(clip,0x2c));
        for (U32 j=0;j<effects311(entry)->count;++j) {
            auto row=effects311(entry)->entries+j;
            if (!(last>=sub_0a0c2b0(row)) && g_1524d10[0x7f]) {
                auto name=sub_09d1400(id);
                sub_0a0c2a0(row);
                sub_0bedc00("Animation '%s' (%s) has effect '%s' on frame %0.2f which is out of range (max frame is %0.2f)\n",
                    entry->field_00,name,"",sub_0a0c2b0(row),last);
            }
        }
    }
}

// @func 0x00277620
void sub_0277620(void*,Unk_AnimArtGroup* group,U32 id) {
    for (I32 i=0;i<group->m_numEntries;++i) if (auto entry=checked311(group->m_pEntries[i],id)) {
        auto table=effects311(entry);
        auto skel=sub_09d13b0(id);
        if (!skel) continue;
        for (U32 j=0;j<table->count;++j) {
            auto row=table->entries+j;
            auto tag=sub_0a0c330(row,0xb726ce12);
            if (!tag) continue;
            U32 joint=sub_09d4640(tag);
            if (joint && sub_09de540(skel->m_38,skel->m_numJoints,joint)<0 && g_1524d10[0x7f]) {
                auto name=sub_09d1400(at<U32>(skel,0x50));
                sub_0a0c2a0(row);
                sub_0bedc00("Animation '%s' (%s) has effect '%s' on frame %0.2f which references joint '%s' which does not exist\n",
                    entry->field_00,name,"",sub_0a0c2b0(row),"");
            }
        }
    }
}

// @func 0x00277420
void sub_0277420(void* p,Unk_AnimArtGroup* group,U32 id,I32) {
    at<void*>(p,0x18)=nullptr;
    if (g_1524d10[0x79]) ValidateAnimTable();
    if (g_1524d10[0x7e]) sub_0277490(p,group,id);
    if (g_1524d10[0x7d]) sub_0277620(p,group,id);
}

// @func 0x002777d0
void sub_02777d0(void*) { if (g_1524d10[0x79]) ValidateAnimTable(); }
static Unk_9f99e0_Entry* anim311(Unk_AnimArtGroupEntry& item) {
    if (!item.m_ppItem) return nullptr;
    auto entry=*item.m_ppItem;
    return *entry->m_pHeader==0x4d494e41?entry:nullptr;
}

// @func 0x002777f0
void sub_02777f0(Unk_AnimTableListener* p,U32 id,Unk_AnimArtGroup* group,void* arg) {
    if (!arg) return;
    at<void*>(p,0x18)=arg;
    for (I32 i=0;i<group->m_numEntries;++i) {
        auto entry=anim311(group->m_pEntries[i]);
        if (entry && entry->m_skelId==id) {
            effects311(entry)=nullptr;
            p->vf_00(entry);
        }
    }
    at<void*>(p,0x18)=nullptr;
}

// @func 0x00277870
void sub_0277870(U32 character) {
    for (U32 i=0;i<g_1724d00;++i) {
        auto group=g_1721d00[i].m_pGroup;
        for (I32 j=0;j<group->m_numEntries;++j) if (auto entry=anim311(group->m_pEntries[j]))
            if (auto table=effects311(entry)) sub_0277310(table,character);
    }
}

// @func 0x00277930
I32 sub_0277930(void*,U32 id,Unk_AnimArtGroup* group) {
    I32 count=0;
    if (id) for (I32 i=0;i<group->m_numEntries;++i) {
        auto entry=anim311(group->m_pEntries[i]);
        if (entry && entry->m_skelId==id) ++count;
    }
    return count;
}

// @func 0x00277980
void sub_0277980(void*) {}

// @func 0x00277990
void sub_0277990(void*) {}
