// TU 1384, 0xbeaed0..0xbeb6f3 (6 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00beaed0 sym=_ZL11sub_0beaed0PcmPKcz
// @func 0x00beaf90 sym=_ZL11sub_0beaf90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0beaed0, sub_0beaf90)

#include "unk/kd-debug.h"
using namespace KdDebug1384;

// @func 0x00beb0b0
void sub_0beb0b0(void* obj,uint32_t flags) {
    Tree* tree=(Tree*)obj;
    if (tree->supported()) sub_0beb0e0(tree,flags);
}

// @func 0x00beb0e0
void sub_0beb0e0(Tree* tree,uint32_t) {
    Node* node=tree->child(0);
    if (!node) return;
    auto pending=(Node**)__builtin_alloca(2*tree->depth*sizeof(Node*));
    auto boxes=(Unk_Aabb*)__builtin_alloca(2*tree->depth*sizeof(Unk_Aabb));
    Unk_Aabb bounds=tree->bounds;
    unsigned depth=0;
    while (node) {
        if (node->leaf()) {
            unsigned count=node->count;
            for (unsigned i=0;i<count;++i)
                tree->get(tree->pair(node,i));
            node=nullptr;
        } else {
            Unk_Aabb left,right;
            split(*node,bounds,left,right);
            pending[depth]=tree->child(node->right);
            new(&boxes[depth++]) Unk_Aabb(right);
            node=tree->child(node->left);
            bounds=left;
        }
        if (!node && depth) {
            node=pending[--depth];
            bounds=boxes[depth];
        }
    }
}

// @func 0x00beb3b0
void sub_0beb3b0(void* obj,uint32_t channel) {
    sub_0c84610(channel);
    Tree* tree=(Tree*)obj;
    if (!tree->supported()) return;
    if (Node* root=tree->child(0)) {
        sub_0c84640("<kdtree>\n");
        sub_0beb420(tree,root,tree->bounds,0);
        sub_0c84640("</kdtree>\n");
    }
}

// @func 0x00beb420
void sub_0beb420(Tree* tree,Node* node,const Unk_Aabb& box,unsigned depth) {
    const char* pad="                                                "+(47-(2*depth>=47 ? 47 : 2*depth));
    auto lo=box.min.m,hi=box.max.m;
    if (node->leaf()) {
        sub_0c84640("%s<leaf min=\"%f %f %f\" max=\"%f %f %f\"%s>\n",pad,
                    lo[0],lo[1],lo[2],hi[0],hi[1],hi[2],node->count ? "" : " /");
        unsigned count=node->count;
        if (!count) return;
        for (unsigned i=0;i<count;++i) {
            Pair* p=tree->pair(node,i);
            auto b=tree->get(p);
            auto a=b.min.m,c=b.max.m;
            sub_0c84640("%s  <prim index=%d object=%d primitive=%d min=\"%f %f %f\" max=\"%f %f %f\" />\n",
                        pad,i,p->object,p->primitive,a[0],a[1],a[2],c[0],c[1],c[2]);
        }
        sub_0c84640("%s</leaf>\n",pad);
    } else {
        sub_0c84640("%s<node axis=%d distance=\"%f\" min=\"%f %f %f\" max=\"%f %f %f\">\n",
                    pad,node->axis,node->distance,lo[0],lo[1],lo[2],hi[0],hi[1],hi[2]);
        Unk_Aabb left,right;
        split(*node,box,left,right);
        if (node->left!=0xffff) sub_0beb420(tree,tree->child(node->left),left,depth+1);
        if (node->right!=0xffff) sub_0beb420(tree,tree->child(node->right),right,depth+1);
        sub_0c84640("%s</node>\n",pad);
    }
}
