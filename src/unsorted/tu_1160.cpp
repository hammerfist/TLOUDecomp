// TU 1160, 0xa32890..0xa32c89 (8 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00a32890 sym=_ZL11sub_0a32890PcmPKcz
// @func 0x00a32950 sym=_ZL11sub_0a32950PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a32890, sub_0a32950)

#include "unk/dmenu.h"


// @func 0x00a32a70
void sub_0a32a70(Unk_DMenuIter* it, Unk_DMenuNode* root) {
    it->m_pCur=root;
    it->m_depth=0;
    it->m_index[0]=0;
}

// @func 0x00a32a90
bool sub_0a32a90(Unk_DMenuIter* it) {
    return it->m_pCur && it->m_pCur->vf_28(0);
}

// @func 0x00a32ab0
Unk_DMenuNode* sub_0a32ab0(Unk_DMenuIter* it) {
    if (!it->m_pCur || it->m_depth==16) return nullptr;
    auto child=it->m_pCur->vf_28(0);
    if (child) {
        const auto depth=++it->m_depth;
        it->m_pCur=child;
        it->m_index[depth]=0;
    }
    return child;
}

// @func 0x00a32b00
Unk_DMenuNode* sub_0a32b00(Unk_DMenuIter* it) {
    if (!it->m_depth || !it->m_pCur || !it->m_pCur->m_pParent) return nullptr;
    auto next=it->m_pCur->m_pParent->vf_28(it->m_index[it->m_depth]+1);
    if (next) {
        it->m_pCur=next;
        ++it->m_index[it->m_depth];
    }
    return next;
}

// @func 0x00a32b60
Unk_DMenuNode* sub_0a32b60(Unk_DMenuIter* it) {
    while (it->m_pCur && it->m_pCur->m_pParent && it->m_depth) {
        --it->m_depth;
        it->m_pCur=it->m_pCur->m_pParent;
        if (auto sibling=sub_0a32b00(it)) return sibling;
    }
    return it->m_pCur=nullptr;
}

// @func 0x00a32bd0
Unk_DMenuNode* sub_0a32bd0(Unk_DMenuIter* it) {
    if (auto child=sub_0a32ab0(it)) return child;
    if (auto sibling=sub_0a32b00(it)) return sibling;
    return sub_0a32b60(it);
}
