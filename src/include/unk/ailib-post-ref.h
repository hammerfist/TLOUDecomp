#ifndef UNK_AILIB_POST_REF_H
#define UNK_AILIB_POST_REF_H
#include "unk/ailib.h"
#include "unk/bound-frame.h"
#include <float.h>

// TU 698 at NPC+0x1340 (stride 0x120) and TU 699.
// The four saved scores are allowed to differ from the source posts.
struct Unk_6da000 {
    Unk_AiPostRef posts[4];
    float scores[4];
    I32 count;
    U8 pad_114[12];
};
static_assert(sizeof(Unk_6da000)==0x120,"NPC post list stride");
inline void resetPost699(Unk_AiPostRef* p) {
    *p={};
    p->m_10=~0u;
    p->m_38=p->m_3a=-1;
}
void sub_06da510(Unk_AiPostRef*,const Unk_AiPostRef*,float);
void sub_0898520(void*,const void*);
void* sub_0898540(void*);
#endif
