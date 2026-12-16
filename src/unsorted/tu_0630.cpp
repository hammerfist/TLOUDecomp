// Original path absent. game/tasks from neighbour-interpolation
// TU 630, 0x064f610..0x064fc62, 10 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/task-transitions.h"


// @func 0x0064f610
void sub_064f610() {
    at<void*>(g_164a780,0xa8)=g_1520398;
}

// @func 0x0064f630
void sub_064f630(void*) { sub_0831870(); }

// @func 0x0064f640
void sub_064f640(void*,I32 mode) {
    sub_049c6d0(0);
    sub_06490e0(mode);
    sub_0652f00(mode);
    if (mode!=1) sub_0610d20(&g_15ff120);
}

// @func 0x0064f680
void sub_064f680(void*,Unk_TaskNode* task,I32 mode) {
    auto menu=(Unk_1568970*)g_1524a70.field_20;
    sub_0a307a0(menu,nullptr);
    sub_0a30870(menu,0);
    sub_0831870();
    if (mode==1) {
        sub_0651970(false);
        sub_04f6490(g_15eed78,true);
        sub_04f9950(g_15eed78,task,true);
        sub_04f7bb0(g_15eed78,task->m_id,0,1);
    } else {
        sub_04f9770(g_15eed78);
        // Q14: one call per branch; the image selects the argument as edi = 1 / 0, not sete.
        // UNRESOLVED: the image also passes task in rsi to sub_04f9770 (which never reads it).
        if (mode==2) {
            sub_06517a0();
            sub_0651970(true);
        } else {
            sub_0651970(false);
        }
    }
}

// @func 0x0064f740
void sub_064f740(void*,Unk_TaskNode* task) {
    if ((sub_08360e0(task) && (sub_08360e0(task)->field_3c&4)) || sub_04acea0(0)) sub_049c6d0(0);
    if (sub_0836e50(task)) {
        if (task->m_flags88&4) sub_06490e0(2);
        sub_049c6d0(0);
    }
}
// Task graph visitor. Data holds the signed remaining depth.

// @func 0x0064fab0
bool sub_064fab0(Unk_TaskNode* task,void* data) {
    auto depth=(intptr_t)data;
    if (task->m_pInfo->m_kind==0x195341cf) {
        U32 id=task->m_pInfo->field_0c;
        if (id && sub_0bc4d50(id,at<U32>(g_1524a70.field_00,0x2f94),nullptr)) {
            static const int priorities[]={4,1,2,3};
            ((Unk_MoviePlayer*)g_1520720)->sub_083cc80(id,0,uintptr_t(depth+1)<=3?priorities[depth+1]:1);
        }
        if (depth>=0) ++depth;
    }
    if (depth>0) {
        if (task->field_a8) {
            auto ids=task->field_a8->m_ids;
            U32 selected[]={ids[0],ids[1],ids[3],ids[4],ids[5],ids[6],ids[8],ids[9]};
            for (U64 k=0;k<8;++k) {
                auto p=(void*)sub_0bc4d50(selected[k],at<U32>(g_1524a70.field_00,0x2f8c),nullptr);
                if (!p) continue;
                for (I32 i=0;i<at<I32>(p,0x50);++i)
                    sub_0705bd0(&g_1622210,at<const char*>(at<void*>(p,0x58),0x18*i),3,nullptr,1,0);
            }
        }
        sub_0836250(task,sub_064fab0,(void*)(depth-1),false);
    }
    return true;
}
static NdMusicManager* music() { return at<NdMusicManager*>(&g_1524a70,0x90); }

// @func 0x0064f7b0
void sub_064f7b0(void*,Unk_TaskNode* task) {
    auto link=sub_08360e0(task);
    if (link && (link->field_3c&4)) sub_049c6d0(0);
    U64 flags=task->m_flags88;
    if (flags&0x10000000) sub_0649d20(3,false);
    else if (flags&0x8000000) sub_0649d20(1,false);
    else if (flags&0x4000000) sub_0649d20(0,false);
    else if (flags&0x20000000) sub_0649d20(2,false);
    else if (flags&0x40000000) sub_0649d20(4,false);
    if (sub_0836630(task)) sub_04f7bb0(g_15eed78,task->m_id,0,0);
    if ((task->m_flags88&0x20) && !task->field_66)
        sub_0af3270(&g_181dd64,at<U32>(task,16),sub_0836140(task)+1);
    sub_064fab0(task,(void*)-1);
    if (task->m_pInfo->m_kind!=0x195341cf) sub_0836250(task,sub_064fab0,(void*)2,false);
    vf<void>(music(),0x20);
    if (auto id=sub_0648fa0(0,task)) music()->sub_072adc0(id);
}

// @func 0x0064fc40
bool sub_064fc40(Unk_TaskNode* node,void* found) {
    if (!sub_0837ae0(node)) return true;
    *(bool*)found=true;
    return false;
}

// @func 0x0064f8e0
void sub_064f8e0(void*,Unk_TaskNode* task,int mode) {
    if (mode!=1) return;
    if (sub_08360e0(task) && ((sub_08360e0(task)->field_3c&2) || (sub_08360e0(task)->field_3c&4)))
        sub_04f9950(g_15eed78,task,false);
    bool found=false;
    sub_0836250(task,sub_064fc40,&found,false);
    if (found) sub_0836140(task);
    U32 id=at<U8>(music(),0x308)?sub_0648fa0(2,task):0;
    if (!id) id=sub_0648fa0(1,task);
    if (id) music()->sub_072adc0(id);
}

// @func 0x0064f9b0
void sub_064f9b0(void*,Unk_TaskNode* task,int,bool flag,bool skip) {
    if (!sub_0836630(task) || sub_08366f0(task)) return;
    auto id=sub_0836450(task);
    sub_0652400(false,id,flag);
    if (!skip) sub_0652400(true,id,flag);
    if (sub_08375f0()) {
        g_saveMgr.Request(1,sub_0810ac0(),at<I32>(&g_saveMgr,0x1b4),0,0,-1,false);
        g_saveMgr.Request(1,g_1647ac0,10,0,4,-1,false);
    }
}
