// TU 698, 0x6da000..0x6da313, unknown path. 8 functions, pending10.
// Four-entry NPC post history. The search compares 1 - score and skips selected bits.
#include "unk/ailib-post-ref.h"


// @func 0x006da000
void sub_06da000(void* storage) {
    auto history=(Unk_6da000*)storage;
    for(auto& post:history->posts) resetPost699(&post);
    history->count=0;
}

// @func 0x006da0e0
void sub_06da0e0(void* storage) { ((Unk_6da000*)storage)->count=0; }

// @func 0x006da0f0
I32 sub_06da0f0(const Unk_6da000* history,const Unk_AiPostRef* post) {
    for(I32 i=0;i<history->count;i++)
        if(sub_06dad20(&history->posts[i],post)) return i;
    return -1;
}

// @func 0x006da160
void sub_06da160(Unk_6da000* history,const Unk_AiPostRef* post) {
    if(history->count<=3) {
        I32 i=history->count++;
        history->posts[i]=*post;
        history->scores[i]=post->m_14;
    }
}

// @func 0x006da1b0
Unk_AiPostRef sub_06da1b0(const void* storage,I32 i) {
    auto history=(const Unk_6da000*)storage;
    Unk_AiPostRef result;
    if(i<history->count && history->scores[i]!=-FLT_MAX)
        sub_06da510(&result,&history->posts[i],history->scores[i]);
    else resetPost699(&result);
    return result;
}

// @func 0x006da230
float sub_06da230(const Unk_6da000* history,I32 i) {
    return i<history->count?history->scores[i]:-FLT_MAX;
}

// @func 0x006da250
float sub_06da250(const Unk_6da000* history,I32 i) {
    if(i<history->count && history->scores[i]!=-FLT_MAX) return 1.f-history->scores[i];
    return FLT_MAX;
}

// @func 0x006da290
I32 sub_06da290(const Unk_6da000* history,const U64* excluded) {
    I32 index=-1;
    float best=FLT_MAX;
    for(I32 i=0;i<history->count;i++) {
        const U64 bit=i;
        if((excluded[bit>>6]>>(bit&63))&1) continue;
        float cost=sub_06da250(history,i);
        if(best>cost) { best=cost; index=i; }
    }
    return index;
}
