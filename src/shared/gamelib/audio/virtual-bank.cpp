// TU 729, gamelib/audio/virtual-bank.cpp. Bank storage and request processing.
// Field and API roles are inferred from the image. External library calls
// are left as declarations. Offsets in bank records are hexadecimal.
#include "unk/audio-729.h"
#include "unk/nd-tu-statics.h"

// @func 0x0072d7c0 sym=_ZL11sub_072d7c0PcmPKcz
// @func 0x0072d880 sym=_ZL11sub_072d880PKcibS0_z
ND_TU_STATIC_HELPERS(sub_072d7c0,sub_072d880)

static const char kBankFile[]="c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/virtual-bank.cpp";
static BankManager729 g_162c0a0;
static U32 g_162cd70[5];
static U64 g_162cd90;


// @func 0x0072d9a0
bool sub_072d9a0(const void* bank,I16 index) {
    if (!bank || index<0) {
        sub_0d62f80("%s(%d) : Invalid parameter.\n",kBankFile,0x71);
        if (g_154b154) return false;
        if (g_1b88284) __builtin_trap();   // otherwise the check goes on with the bad arguments [V 0x72d9f0]
    }
    if (at729<U32>(bank,0)!=0x6b6c4253 || index>=at729<I16>(bank,0x38)) return false;
    const U8* entry=sub_0d1bb70(bank)+36*index;
    return (entry[10]&64) || entry[8];
}

static inline U32 step729(U32* s) {
    // Q14: Accumulate the carry with the first product before the other taps.
    U64 sum = s[4] + 0x7dd4ffc7ull*s[3] + 0x5d4ull*s[2] + 0x6f0ull*s[1] + 0x13fbull*s[0];
    s[3]=s[2];
    s[2]=s[1];
    s[1]=s[0];
    s[4]=sum>>32;
    return s[0]=sum;
}


// @func 0x0072da50
void sub_072da50(U32* s,U32 seed) {
    for (U32 i=0;i<5;++i) s[i]=seed;
    for (U32 i=0;i<20;++i) step729(s);
}


// @func 0x0072dad0
U32 sub_072dad0(U32* s) { return step729(s); }

// @func 0x0072db20
U32 sub_072db20(U32* s) { return step729(s); }

// @func 0x0072db70
float sub_072db70(U32* s) { return (float)step729(s)/4294967808.f; }

// @func 0x0072dbd0
void sub_072dbd0(BankManager729* m) { memset(m,0,sizeof(*m)); }

// @func 0x00735d60 sym=_GLOBAL__sub_I_virtual_bank.cpp
static struct Init729 {
    Init729() {
        memset(&g_162c0a0,0,sizeof g_162c0a0);
        g_162cd70[4]=0x5bdc4053u;   // Q14: the last word is stored first, as in the original
        g_162cd70[0]=3564182914u;
        g_162cd70[1]=2316329965u;
        g_162cd70[2]=466907400u;
        g_162cd70[3]=3118929912u;
        __atomic_exchange_n(&g_162cd90,0,__ATOMIC_SEQ_CST);
    }
} init729;


// @func 0x0072ea30
I32 sub_072ea30(BankManager729* m,void*,I32 code) {
    m->error=code;
    if (code<=-19) strerror(code);
    return code;
}


// @func 0x007320a0
I32 sub_07320a0(BankManager729* m) {
    if (!m->ready) return m->error=-2;
    m->request=true;
    return 0;
}


// @func 0x007320c0
I32 sub_07320c0(BankManager729* m,U32 size,U8 a,U8 b) {
    if (!m->ready) return m->error=-2;
    if (m->releasing) return -17;
    if (m->held || m->pending) return -15;
    if (size==~0u) size=m->capacity-0x400;
    if (((size+0x47f)&~127u)>m->capacity) return -13;
    m->pending=true;
    m->reserved=size;
    m->optionA=a;
    m->optionB=b;
    return 0;
}


// These status checks test a whole byte against zero. Read the stored
// representation without assuming that every set flag has the value 1.
static inline bool flag729(const bool& flag) {
    return at729<U8>(&flag,0)!=0;
}

// @func 0x00732140
I32 sub_0732140(BankManager729* m,void** data,U32* size) {
    *data=nullptr;
    *size=0;
    if (!flag729(m->ready)) return m->error=-2;
    if (flag729(m->held)) {
        *data=m->memory;
        *size=m->reserved;
    } else if (!flag729(m->pending)) return -14;
    return 0;
}


// @func 0x00732190
I32 sub_0732190(BankManager729* m) {
    if (!m->ready) return m->error=-2;
    if (m->pending) return -15;
    if (!m->held) return 0;
    if (m->releasing) return -17;
    m->releasing=true;
    return 0;
}


// @func 0x007321e0
I32 sub_07321e0(BankManager729* m,bool* done) {
    if (!flag729(m->ready)) return m->error=-2;
    *done=true;
    if (!flag729(m->held)) return 0;
    if (!flag729(m->releasing)) return -16;
    *done=false;
    return 0;
}


// @func 0x00735620
void sub_0735620() { sub_07320a0(&g_162c0a0); }

// @func 0x00735640
I32 sub_0735640(U32 size,U8 a,U8 b) { return sub_07320c0(&g_162c0a0,size,a,b); }

// @func 0x007356c0
I32 sub_07356c0(void** data,U32* size) { return sub_0732140(&g_162c0a0,data,size); }

// @func 0x00735720
I32 sub_0735720() { return sub_0732190(&g_162c0a0); }

// @func 0x00735770
I32 sub_0735770(bool* done) { return sub_07321e0(&g_162c0a0,done); }

// Set bits of one word, counted in two 32-bit halves [V 0x7335b3, 0x73375b].
static inline U32 ones729(U32 v) {
    v-=(v>>1)&0x55555555;
    v=((v>>2)&0x33333333)+(v&0x33333333);
    return (((v+(v>>4))&0x0f0f0f0f)*0x01010101)>>24;
}
static inline U32 ones729(U64 v) { return ones729((U32)v)+ones729((U32)(v>>32)); }
static U32 count729(const U64* bits) {
    U32 n=0;
    for (U32 i=0;i<64;++i) n+=ones729(bits[i]);
    return n;
}


// Index of the lowest set bit of a non-zero word.
static inline U32 lowest729(U64 v) { return ones729((v&(0-v))-1); }
// First set bit of a 4096-bit map, 4096 when there is none [V 0x733281].
static inline U32 firstBit729(const U64* bits) {
    U32 base=0;
    U64 value;
    while (!(value=*bits)) {
        ++bits;
        base+=64;
        if (base>=4096) return 4096;
    }
    const U32 found=base+lowest729(value);
    return found<4096 ? found : 4096;
}

// @func 0x00733570
// NOTE: the word after the first is read before the bound test, so the search from the last word
// reads one word past the map; its result is then clipped to 4096 (kept as compiled).
U32 sub_0733570(const U64* bits,U32 index) {
    if (++index>=4096) return 4096;
    const U64* next=&bits[index>>6];
    const U32 bit=index&63;
    U64 value=*next&(~0ull<<bit);
    U32 found;
    if (value) {
        found=(index&~63u)+lowest729(value);
    } else {
        U32 base=index+(64-bit);
        ++next;
        while (!(value=*next)) {
            base+=64;
            ++next;
            if (base>=4096) return 4096;
        }
        found=base+lowest729(value);
    }
    return found<4096 ? found : 4096;
}


// @func 0x007336f0
bool sub_07336f0(BankManager729* m) { return flag729(m->ready) && count729(m->bits[1]); }

// @func 0x00735b40
bool sub_0735b40() { return sub_07336f0(&g_162c0a0); }

// @func 0x00735a10
U32 sub_0735a10() {
    auto& m=g_162c0a0;
    // 0x735a10 tests the whole flag byte against zero.
    U32 count=0;
    I32 error=-2;
    if (flag729(m.ready)) {
        count=count729(m.bits[4]);
        error=0;
    }
    m.error=error;
    return count;
}


// @func 0x00733250
I32 sub_0733250(BankManager729* m,U32* total) {
    if (total) *total=0;
    if (!m->ready) return m->error=-2;
    I32 error=-3;   // Q14: one store of the result at the end
    if (total) {
        auto* bits=m->bits[3];
        for (U32 i=firstBit729(bits);i<m->count;i=sub_0733570(bits,i))
            *total+=(m->banks[i].length+127)&~127u;
        error=0;
    }
    return m->error=error;
}

// @func 0x00733560
I32 sub_0733560(BankManager729* m,U32* total) { return sub_0733250(m,total); }

// @func 0x00735980
U32 sub_0735980() {
    U32 size=0;
    sub_0733250(&g_162c0a0,&size);
    return size;
}


// @func 0x0072df00
Bank729* sub_072df00(BankManager729* m,U32 keep) {
    if (!m->banks || !m->count) return nullptr;
    auto* bits=m->bits[0];
    if (keep && count729(bits)+keep>=m->count) return nullptr;
    for (U32 word=0;word<64;++word) {
        if (bits[word]==~0ull) continue;
        U32 index=word*64+__builtin_ctzll(~bits[word]);
        if (index>=m->count) break;
        bits[word]|=1ull<<(index&63);
        auto* bank=m->banks+index;
        memset(bank,0,sizeof *bank);
        return bank;
    }
    return nullptr;
}

template<class Node> static Node* first729(Node* n) {
    if (n) while (n->left) n=n->left;
    return n;
}
template<class Node> static Node* next729(Node* n) {
    if (n->right) return first729(n->right);
    while (n->parent && n->parent->right==n) n=n->parent;
    return n->parent;
}

static I32 sum729(BankManager729* m,U32* total,SizeNode729* root) {
    if (total) *total=0;
    if (!m->ready) return m->error=-2;
    if (!total) return m->error=-3;
    for (auto* p=first729(root);p;p=next729(p)) *total+=p->key.size;
    return m->error=0;
}

// Q14: Keep the current node on the left of the parent comparison.
static SizeNode729* nextSize729(SizeNode729* n) {
    if (n->right) return first729(n->right);
    while (n->parent && n == n->parent->right) n = n->parent;
    return n->parent;
}

// Q14: Read the tree root after the output and readiness checks.
static I32 sumRoot729(BankManager729* m,U32* total,U32 index) {
    if (total) *total=0;
    if (!m->ready) return m->error=-2;
    I32 result = -3;
    if (total) {
        U32 sum = 0;
        for (auto* p = first729(m->roots[index]); p; p = nextSize729(p))
            sum += p->key.size;
        *total = sum;
        result = 0;
    }
    return m->error = result;
}

// @func 0x007330a0
I32 sub_07330a0(BankManager729* m,U32* total) { return sumRoot729(m,total,0); }

// @func 0x00733130
I32 sub_0733130(BankManager729* m,U32* total) { return sumRoot729(m,total,1); }

// @func 0x007331c0
I32 sub_07331c0(BankManager729* m,U32* total) { return sumRoot729(m,total,2); }

// @func 0x007333b0
I32 sub_07333b0(BankManager729* m,U32* total) { return sumRoot729(m,total,0); }

// @func 0x00733440
I32 sub_0733440(BankManager729* m,U32* total) { return sumRoot729(m,total,1); }

// @func 0x007334d0
I32 sub_07334d0(BankManager729* m,U32* total) { return sumRoot729(m,total,2); }

template<class Node> static void rotate729(Node*& root,Node* child) {
    auto* parent=child->parent;
    auto* above=parent->parent;
    if (child==parent->left) {
        parent->left=child->right;
        if (parent->left) parent->left->parent=parent;
        child->right=parent;
    } else {
        parent->right=child->left;
        if (parent->right) parent->right->parent=parent;
        child->left=parent;
    }
    if (!above) root=child;
    else if (parent==above->left) above->left=child;
    else above->right=child;
    child->parent=above;
    parent->parent=child;
}
template<class T> static I32 compare729(T a,T b) { return a==b?0:a<b?-1:1; }
static I32 compare729(const char* a,const char* b) { return strcmp(a,b); }
template<class Node,class Key>
static bool insert729(Node*& root,Node* node,const Key& key,Bank729* bank) {
    if (!node) return false;
    Node** link=&root;
    Node* parent=nullptr;
    while (*link) {
        parent=*link;
        I32 order=compare729(key,parent->key);
        if (!order) return false;
        link=order<0 ? &parent->left : &parent->right;
    }
    node->parent=parent;
    node->left=node->right=nullptr;
    node->priority=step729(g_162cd70);
    node->key=key;
    node->bank=bank;
    *link=node;
    while (node->parent && node->parent->priority>node->priority)
        rotate729(root,node);
    return true;
}


// @func 0x0072e1d0
bool sub_072e1d0(SizeNode729** tree,SizeNode729* node,const SizeKey729* key,Bank729** value) {
    return insert729(*tree,node,*key,*value);
}

// @func 0x0072e3b0
bool sub_072e3b0(AddrNode729** tree,AddrNode729* node,const U64* key,Bank729** value) {
    return insert729(*tree,node,*key,*value);
}


// @func 0x0072e560
void sub_072e560(Hash729* table,I32 count,const char* file,U32 line,const char* func) {
    table->Init(count,file,line,func);
}


// @func 0x00735c70
Hash729::Iter sub_0735c70(Hash729* table,U32 key,const HashValue729* value) {
    auto** bucket=table->BucketFor(key);
    RECON_ASSERTF(table->m_pDeadList,"m_pDeadList != NULL",".\\corelib/containers/hashtable.h",
                  "Insert",0x1b4,"Hash table overflow");
    auto* node=table->m_pDeadList;
    table->m_pDeadList=node->next;
    node->key=key;
    node->value=*value;
    node->prev=nullptr;
    if (auto* head=*bucket) {
        node->next=head;
        head->prev=node;
        *bucket=node;
    } else {
        *bucket=node;
        node->next=nullptr;
    }
    return {bucket,node};
}

static bool test729(const U64* bits,U32 index) {
    return (bits[index>>6]>>(index&63))&1;
}
static void mark729(U64* bits,U32 index,bool value=true) {
    U64 mask=1ull<<(index&63);
    if (value) bits[index>>6]|=mask;
    else bits[index>>6]&=~mask;
}
static Bank729* resolve729(BankManager729* m,U64 ticket) {
    U32 slot=(ticket>>48)&4095;
    if (slot>=m->count || !test729(m->bits[0],slot) || (I64)ticket<=0) return nullptr;
    auto* b=m->banks+slot;
    if (!b || b->id!=(U32)ticket || !test729(b->references,(ticket>>32)&1023)) return nullptr;
    return b;
}


// @func 0x00732320
I32 sub_0732320(BankManager729* m,Info729* info,Bank729* b) {
    if (!info) return -3;
    if (!b) {
        info->status=0;
        return -10;
    }
    info->memory=b->memory;
    U32 aligned=~0u,bytes=~0u;
    switch (b->kind) {
    case 1:
        info->status=2;
        info->size=b->size;
        info->loaded=info->references=0;
        info->handle=nullptr;
        info->name[0]=0;
        return 0;
    case 2: case 3: case 4:
        info->status=b->kind==3 && b->state==5 ? 4 : 3;
        if (b->memory && b==m->active) {
            aligned=(b->length+127)&~127u;
            bytes=at729<U32>(m,0x184);
        }
        break;
    case 5: case 6: case 7: case 8:
        info->status=b->kind;
        bytes=b->length;
        aligned=(bytes+127)&~127u;
        break;
    default: info->status=1;
    }
    info->size=aligned;
    info->loaded=bytes==~0u ? 0 : bytes;
    info->references=0;
    for (auto bits : b->references) info->references+=__builtin_popcountll(bits);
    info->handle=b->handle;
    strncpy(info->name,b->name,128);
    info->name[127]=0;
    return 0;
}
// Q14: the address by reference and on the left of the comparisons, the end address from the pointer.
static Bank729* containing729(BankManager729* m,const U64& address) {
    AddrNode729* match=nullptr;
    auto* node=m->addressRoot;
    while (node) {
        if (address==node->key) {
            match=node;
            break;
        }
        if (address<node->key) node=node->left;
        else {
            match=node;
            node=node->right;
        }
    }
    auto* bank=match?match->bank:nullptr;
    return bank && (U64)bank->memory<=address && address<(U64)((U8*)bank->memory+bank->size) ? bank : nullptr;
}


// @func 0x00732220
I32 sub_0732220(BankManager729* m,Info729* out,U64 ticket) {
    if (out) memset(out,0,sizeof *out);
    if (!flag729(m->ready)) return m->error=-2;
    auto* b=resolve729(m,ticket);
    if (!b) {
        if (out) out->status=0;
        return m->error=-10;
    }
    return sub_072ea30(m,nullptr,sub_0732320(m,out,b));
}

// @func 0x007327e0
I32 sub_07327e0(BankManager729* m,Info729* out,U64 address) {
    if (out) memset(out,0,sizeof *out);
    if (!m->ready) return m->error=-2;
    auto* b=containing729(m,address);
    if (!b) {
        if (out) out->status=0;
        return m->error=-10;
    }
    return sub_072ea30(m,nullptr,sub_0732320(m,out,b));
}

// @func 0x007328e0
I32 sub_07328e0(BankManager729* m,Info729* out) {
    if (out) memset(out,0,sizeof *out);
    if (!m->ready) return m->error=-2;
    if (!m->active) {
        // Q14: Clear the result status explicitly when no bank is available.
        if (out) out->status = 0;
        return -10;
    }
    return sub_072ea30(m,nullptr,sub_0732320(m,out,m->active));
}

// @func 0x00732970
I32 sub_0732970(BankManager729* m,Info729* out,bool restart) {
    if (out) memset(out,0,sizeof *out);
    if (!m->ready) return m->error=-2;
    Bank729* bank;
    if (restart) {
        m->cursor=0;
        auto* n=first729(m->addressRoot);
        bank=n?n->bank:nullptr;
    } else bank=containing729(m,m->cursor);
    if (!bank) {
        if (out) out->status=0;
        m->cursor=0;
        return -10;
    }
    sub_0732320(m,out,bank);
    m->cursor=(U64)bank->memory+bank->size;
    return 0;
}

// Q14: the current node on the left of the parent comparison, as nextSize729.
static NameNode729* nextName729(NameNode729* n) {
    if (n->right) return first729(n->right);
    while (n->parent && n==n->parent->right) n=n->parent;
    return n->parent;
}
static NameNode729* lowerName729(NameNode729* root,const char* name) {
    NameNode729* result=nullptr;
    // Q14: the empty tree and the missing left child leave at once; the result is the same.
    if (!root) return nullptr;
    while (root) {
        I32 cmp=strcmp(name,root->key);
        if (!cmp) return root;
        if (cmp<0) {
            if (!root->left) return root;
            result=root;
            root=root->left;
        } else root=root->right;
    }
    return result;
}


// @func 0x00732ac0
I32 sub_0732ac0(BankManager729* m,Info729* out,bool restart) {
    if (out) memset(out,0,sizeof *out);
    if (!m->ready) return m->error=-2;
    NameNode729* n;
    if (restart) {
        m->name[0]=0;
        n=first729(m->names);
    } else n=m->name[0] ? lowerName729(m->names,m->name) : nullptr;
    Bank729* bank=n ? n->bank : nullptr;
    if (!bank) {
        if (out) out->status=0;
        m->name[0]=0;
        return -10;
    }
    sub_0732320(m,out,bank);
    auto* next=nextName729(&bank->byName);
    if (next && next->bank) {
        strncpy(m->name,next->bank->name,128);
        m->name[127]=0;
    } else m->name[0]=0;
    return 0;
}

// @func 0x00732c50
I32 sub_0732c50(BankManager729* m,U32* count) {
    if (count) *count=0;
    if (!flag729(m->ready)) return m->error=-2;
    I32 error=-3;
    if (count) {
        *count=count729(m->bits[4]);
        error=0;
    }
    return m->error=error;
}

// @func 0x00732da0
I32 sub_0732da0(BankManager729* m,Stats729* out) {
    if (!out) return -3;
    memset(out,0,sizeof *out);
    if (!m->ready) return m->error=-2;
    for (U32 i=0;i<3;++i) sum729(m,&out->totals[i],m->roots[i]);
    sub_0733250(m,&out->aligned);
    out->pool=m->pool;
    out->freeStart=m->freeStart;
    out->offset=(U64)m->freeStart-(U64)m->memory;
    out->remaining=m->remaining;
    out->used=count729(m->bits[0]);
    out->unused=m->count-out->used;
    out->count=m->count;
    return m->error=0;
}


// @func 0x007357d0
I32 sub_07357d0(Info729* out,U64 ticket) { return sub_0732220(&g_162c0a0,out,ticket); }

// @func 0x007357f0
void sub_07357f0(Info729* out,U64 address) { sub_07327e0(&g_162c0a0,out,address); }

// @func 0x007358e0
void sub_07358e0(Info729* out) { sub_07328e0(&g_162c0a0,out); }

// @func 0x00735960
I32 sub_0735960(Stats729* out) { return sub_0732da0(&g_162c0a0,out); }

// @func 0x007359b0
bool sub_07359b0(Info729* out,bool first) { return !sub_0732970(&g_162c0a0,out,first); }

// @func 0x007359e0
bool sub_07359e0(Info729* out,bool first) { return !sub_0732ac0(&g_162c0a0,out,first); }


// @func 0x007312c0
Bank729* sub_07312c0(BankManager729* m,const char* name) {
    if (!name || !*name) return nullptr;
    auto* n=m->names;
    while (n) {
        I32 cmp=strcmp(name,n->key);
        if (!cmp) return n->bank;
        n=cmp<0 ? n->left : n->right;
    }
    return nullptr;
}

template<class Node> static bool member729(Node* root,Node* node) {
    if (!node) return false;
    while (node->parent && node!=root) node=node->parent;
    return node==root;
}
template<class Node> static bool remove729(Node*& root,Node* node) {
    if (!member729(root,node)) return false;
    while (node->left || node->right) {
        bool left=node->left && (!node->right || node->left->priority<node->right->priority);
        rotate729(root,left?node->left:node->right);
    }
    if (!node->parent) root=nullptr;
    else if (node->parent->left==node) node->parent->left=nullptr;
    else node->parent->right=nullptr;
    node->parent=nullptr;
    node->priority=0;
    return true;
}

// @func 0x00731330
bool sub_0731330(SizeNode729** tree,SizeNode729* node) { return remove729(*tree,node); }

// @func 0x00733ba0
bool sub_0733ba0(NameNode729** tree,NameNode729* node) { return remove729(*tree,node); }

// @func 0x00735320
bool sub_0735320(AddrNode729** tree,AddrNode729* node) { return remove729(*tree,node); }

// @func 0x00731700
bool sub_0731700(NameNode729** tree,NameNode729* node,const char** key,Bank729** value) {
    return insert729(*tree,node,*key,*value);
}

// @func 0x00731550
U32 sub_0731550(const U64* references) {
    for (U32 i=0;i<16;++i)
        if (references[i]!=~0ull) return i*64+__builtin_ctzll(~references[i]);
    return 1024;
}


// @func 0x0072e6a0
void ValidateMemoryIntegrity(BankManager729* m) {
    auto* n=first729(m->addressRoot);
    U64 address=n?n->key:0;
    for (;n;n=next729(n)) {
        RECON_ASSERT(address==n->key,"pNextAddr == pAddr",kBankFile,"ValidateMemoryIntegrity",0x15fb);
        RECON_ASSERT(n->bank,"pBank != NULL",kBankFile,"ValidateMemoryIntegrity",0x1601);
        address=n->key+n->bank->size;
    }
    U32 used=0,cached=0,freeBytes=0;
    I32 first=sub_07330a0(m,&used);
    I32 second=sub_0733130(m,&cached);
    RECON_ASSERT(first>=0,"nResult1 >= 0",kBankFile,"ValidateMemoryIntegrity",0x1624);
    RECON_ASSERT(second>=0,"nResult2 >= 0",kBankFile,"ValidateMemoryIntegrity",0x1625);
    I32 third=sub_07331c0(m,&freeBytes);
    RECON_ASSERT(third>=0,"nResult3 >= 0",kBankFile,"ValidateMemoryIntegrity",0x1626);
    RECON_ASSERT(used+cached+freeBytes==m->remaining,
        "(nAllocatedMemSize + nUnreferencedMemSize + nFreeMemSize) == (I32)m_uActiveBankMemSize",
        kBankFile,"ValidateMemoryIntegrity",0x1627);
}


// @func 0x007339a0
// The caller at 0x7307f7 reads b->handle directly after this call.
void sub_07339a0(BankManager729* m,Bank729* b,void* data) {
    void* handle=sub_0d10920(data);
    if (!handle) {
        b->handle=nullptr;
        return;
    }
    sub_0d37d40();
    const auto* banks=m->banks;
    I32 count=sub_0d10f80(handle);
    U32 index=b-banks;
    for (I32 i=0;i<count;++i) {
        char name[256];
        if (!sub_0d11020(handle,(I16)i,name)) continue;
        bool valid=sub_072d9a0(handle,(I16)i);
        U32 sid=sub_0be8610(0xb766a143,name,true);
        if (valid) {
            HashValue729 value={index,(U32)i};
            sub_0735c70(&m->table,sid,&value);
            ++m->entries;
            if (m->entries>m->peak) m->peak=m->entries;
        }
    }
    sub_0d37d50();
    b->handle=handle;
}


// @func 0x0072ee30
void sub_072ee30(BankManager729* m,Bank729* bank,bool release) {
    auto* handle=bank->handle;
    if (!handle) return;
    sub_0d37d40();
    const auto* banks=m->banks;
    I32 count=sub_0d10f80(handle);
    U32 index=bank-banks;
    for (I32 i=0;i<count;++i) {
        char name[256];
        if (!sub_0d11020(handle,(I16)i,name)) continue;
        U32 sid=sub_0be8610(0xb766a143,name,true);
        auto** bucket=m->table.BucketFor(sid);
        for (auto* n=*bucket;n;) {
            auto* next=n->next;
            if (n->key==sid && n->value.a==index) {
                m->table.Erase({bucket,n});
                --m->entries;
            }
            n=next;
        }
    }
    sub_0d37d50();
    sub_0d10d30(handle,release);
    bank->state=14;
    if (release) bank->handle=nullptr;
}

static bool referenced729(Bank729* b) {
    for (U64 bits:b->references) if (bits) return true;
    return false;
}

// @func 0x007318e0
bool sub_07318e0(BankManager729* m,Bank729* b) {
    if (b<m->banks || b>=m->banks+m->count) return false;
    U32 index=b-m->banks;
    if (index>4095 || !test729(m->bits[0],index)) return false;
    if (member729(m->names,&b->byName)) return false;
    for (auto* root:m->roots) if (member729(root,&b->bySize)) return false;
    if (member729(m->addressRoot,&b->addr) || referenced729(b)) return false;
    if (b->handle) sub_072ee30(m,b,true);
    memset(b,0,sizeof *b);
    for (U32 i=0;i<4;++i) mark729(m->bits[i],index,false);
    return true;
}


// @func 0x00731f00
void sub_0731f00(BankManager729* m,Bank729* bank,bool removeName) {
    RECON_ASSERT(bank,"pBank != NULL",kBankFile,"DeferredBankUnloadInternal",0xee4);
    U32 index=bank-m->banks;
    RECON_ASSERT(index<4096 && test729(m->bits[0],index),"m_aAllocBits.GetBit(iBank)",
                 kBankFile,"DeferredBankUnloadInternal",0xeeb);
    if (removeName) {
        sub_0733ba0(&m->names,&bank->byName);
        if (index<4096) mark729(m->bits[4],index,false);
    }
    if (index<4096) mark729(m->bits[2],index);
}
static void linkSize729(BankManager729* m,U32 tree,Bank729* b) {
    SizeKey729 key={(I32)b->size,(U64)b->memory};
    sub_072e1d0(&m->roots[tree],&b->bySize,&key,&b);
}
static void linkAddress729(BankManager729* m,Bank729* b) {
    U64 address=(U64)b->memory;
    sub_072e3b0(&m->addressRoot,&b->addr,&address,&b);
}

// @func 0x00731cd0
I32 sub_0731cd0(BankManager729* m,U64 ticket) {
    if (!m->ready) return m->error=-2;
    auto* b=resolve729(m,ticket);
    if (!b) return m->error=-10;
    mark729(b->references,(ticket>>32)&1023,false);
    if (!referenced729(b)) {
        if ((m->field_1bc&1) && (b->kind<6 || b->kind>8)) {
            b->id=0;
            if (sub_0731330(&m->roots[0],&b->bySize)) linkSize729(m,1,b);
            m->field_1b1=true;
        } else sub_0731f00(m,b,true);
    }
    return 0;
}

// @func 0x00735600
I32 sub_0735600(U64 ticket) { return sub_0731cd0(&g_162c0a0,ticket); }

static void freePools729(BankManager729* m) {
    using Release=void (*)(void*);
    if (m->pool && m->hooks[8]) ((Release)m->hooks[8])(m->pool);
    if (m->aux && m->hooks[10]) ((Release)m->hooks[10])(m->aux);
    memset(m,0,sizeof *m);
}

// @func 0x0072dbf0
I32 sub_072dbf0(BankManager729* m,const Config729* config) {
    if (m->ready) return m->error=-1;
    memset(m,0,sizeof *m);
    if (!config || !config->count || config->count>4096) return m->error=-3;
    for (auto* hook:config->hooks) if (!hook) return m->error=-3;
    memcpy(m->hooks,config->hooks,sizeof m->hooks);
    m->count=config->count;
    m->poolSize=config->poolSize&~127u;
    m->auxSize=config->auxSize&~127u;
    m->field_1bc=config->flags;
    m->tableSize=(config->count*sizeof(Bank729)+127)&~127u;
    if (m->tableSize>=m->auxSize) {
        freePools729(m);
        return m->error=-5;
    }
    using Alloc=void* (*)(U32,U32);
    m->pool=((Alloc)m->hooks[7])(m->poolSize,128);
    m->aux=((Alloc)m->hooks[9])(m->auxSize,128);
    if (!m->pool || !m->aux || ((U64)m->pool&0xfffff) || ((U64)m->aux&127)) {
        freePools729(m);
        return m->error=-4;
    }
    m->banks=(Bank729*)m->aux;
    m->memory=m->freeStart=m->pool;
    m->capacity=m->remaining=m->poolSize;
    auto* bank=sub_072df00(m,0);
    if (!bank) {
        freePools729(m);
        return m->error=-5;
    }
    bank->memory=m->memory;
    bank->size=m->capacity;
    bank->id=~0u;
    bank->kind=1;
    linkSize729(m,2,bank);
    linkAddress729(m,bank);
    sub_072e560(&m->table,config->entries,"",0,"");
    m->ready=true;
    ValidateMemoryIntegrity(m);
    return m->error=0;
}

// @func 0x00735540
I32 sub_0735540(const Config729* config) { return sub_072dbf0(&g_162c0a0,config); }

static void assignTicket729(BankManager729* m,Bank729* b,U32 ref,U64* out) {
    U32 index=b-m->banks;
    *out=(U64(index&4095)<<48)|(U64(ref)<<32)|b->id;
    mark729(b->references,ref);
}

// @func 0x00730e10
I32 sub_0730e10(BankManager729* m,U64* ticket,const char* name) {
    if (!m->ready) return m->error=-2;
    if (!ticket) return m->error=-3;
    *ticket=0;
    if (!name || !*name) return m->error=-3;
    auto* b=sub_07312c0(m,name);
    if (b) {
        if (referenced729(b) || b->kind==1) {
            U32 ref=sub_0731550(b->references);
            if (ref>=1024) return m->error=-7;
            assignTicket729(m,b,ref,ticket);
        } else {
            b->id=step729(g_162cd70);
            if (!b->id) b->id=1;
            assignTicket729(m,b,0,ticket);
            if (sub_0731330(&m->roots[1],&b->bySize)) linkSize729(m,0,b);
        }
        return m->error=0;
    }
    b=sub_072df00(m,4);
    if (!b) return m->error=-8;
    strncpy(b->name,name,128);
    b->name[127]=0;
    const char* key=b->name;
    if (!sub_0731700(&m->names,&b->byName,&key,&b)) {
        memset(b->name,0,128);
        sub_07318e0(m,b);
        return m->error=-9;
    }
    b->id=step729(g_162cd70);
    if (!b->id) b->id=1;
    b->kind=2;
    b->state=1;
    assignTicket729(m,b,0,ticket);
    U32 slot=b-m->banks;
    if (slot<4096) {
        mark729(m->bits[4],slot);
        mark729(m->bits[1],slot);
        mark729(m->bits[3],slot,false);
    }
    return m->error=0;
}

// @func 0x007355d0
U64 sub_07355d0(const char* name) {
    U64 ticket;
    sub_0730e10(&g_162c0a0,&ticket,name);
    return ticket;
}


// @func 0x00734860
I32 AllocateBankMemoryInternal(BankManager729* m,Bank729* b,Bank729* block) {
    ValidateMemoryIntegrity(m);
    if (!b || !block) return -3;
    RECON_ASSERT(b->kind==3 && !b->memory && !member729(m->roots[0],&b->bySize) &&
                 !member729(m->addressRoot,&b->addr),
                 "(pNewBank->m_vbState == kVbAllocating) && (pNewBank->m_pMem == NULL) && "
                 "!m_allocSizeTreap.IsLinked(&pNewBank->m_sizeNode) && !m_addrTreap.IsLinked(&pNewBank->m_addrNode)",
                 kBankFile,"AllocateBankMemoryInternal",0x14e6);
    RECON_ASSERT(block->kind==1 && block->memory && member729(m->roots[2],&block->bySize) &&
                 member729(m->addressRoot,&block->addr),
                 "(pFreeBlock->m_vbState == kVbEmpty) && (pFreeBlock->m_pMem != NULL) && "
                 "m_freeSizeTreap.IsLinked(&pFreeBlock->m_sizeNode) && m_addrTreap.IsLinked(&pFreeBlock->m_addrNode)",
                 kBankFile,"AllocateBankMemoryInternal",0x14ed);
    if (b->kind!=3 || block->kind!=1) return -6;
    I32 bytes=(b->length+127)&~127u;
    if (bytes>(I32)block->size) return -11;
    if (bytes<=0) return -3;
    sub_0731330(&m->roots[2],&block->bySize);
    sub_0735320(&m->addressRoot,&block->addr);
    b->memory=block->memory;
    b->size=bytes;
    block->size-=bytes;
    block->memory=block->size ? (U8*)block->memory+bytes : nullptr;
    linkSize729(m,referenced729(b)?0:1,b);
    linkAddress729(m,b);
    if (block->size) {
        linkSize729(m,2,block);
        linkAddress729(m,block);
    } else sub_07318e0(m,block);
    ValidateMemoryIntegrity(m);
    return 0;
}

template<class Node> static Node* previous729(Node* node) {
    if (node->left) {
        node=node->left;
        while (node->right) node=node->right;
        return node;
    }
    while (node->parent && node==node->parent->left) node=node->parent;
    return node->parent;
}
static void unlinkFree729(BankManager729* m,Bank729* bank) {
    sub_0731330(&m->roots[2],&bank->bySize);
    sub_0735320(&m->addressRoot,&bank->addr);
    sub_07318e0(m,bank);
}
static Bank729* freeBlock729(BankManager729* m,void* address,U32 bytes) {
    auto* block=sub_072df00(m,0);
    if (block) {
        block->memory=address;
        block->size=bytes;
        block->id=~0u;
        block->kind=1;
        linkSize729(m,2,block);
        linkAddress729(m,block);
    }
    return block;
}

static void merge729(BankManager729* m,U8*& address,U32& size,AddrNode729* left,AddrNode729* right) {
    while (left && left->bank->kind==1) {
        auto* block=left->bank;
        if ((U8*)block->memory+block->size!=address) break;
        left=previous729(left);
        address=(U8*)block->memory;
        size+=block->size;
        unlinkFree729(m,block);
    }
    while (right && right->bank->kind==1) {
        auto* block=right->bank;
        if (address+size!=block->memory) break;
        right=next729(right);
        size+=block->size;
        unlinkFree729(m,block);
    }
}


// @func 0x00734da0
Bank729* sub_0734da0(BankManager729* m,Bank729* b) {
    ValidateMemoryIntegrity(m);
    if (!b) return nullptr;
    if (b->handle) sub_072ee30(m,b,true);
    auto* address=(U8*)b->memory;
    U32 size=b->size;
    U32 index=referenced729(b) || b->kind==1 ? 0 : 1;
    bool linked=member729(m->roots[index],&b->bySize);
    if (linked) {
        auto* left=previous729(&b->addr);
        auto* right=next729(&b->addr);
        sub_0731330(&m->roots[index],&b->bySize);
        sub_0735320(&m->addressRoot,&b->addr);
        merge729(m,address,size,left,right);
    }
    b->memory=nullptr;
    b->size=0;
    U32 slot=b-m->banks;
    if (slot<4096) mark729(m->bits[1],slot,false);
    auto* block=linked ? freeBlock729(m,address,size) : nullptr;
    if (block) m->field_1b1=true;
    ValidateMemoryIntegrity(m);
    return block;
}


// @func 0x0072f130
void WorkBankUnloadInternal(BankManager729* m) {
    auto* bits=m->bits[2];
    for (U32 i=firstBit729(bits);i<m->count;i=sub_0733570(bits,i)) {
        if (test729(m->bits[1],i)) continue;
        auto* bank=m->banks+i;
        if (bank->kind<=1) {
            mark729(bits,i,false);
            continue;
        }
        bool unreferenced=!referenced729(bank);
        RECON_ASSERT(unreferenced || m->field_1b4,"bUnreferenced || m_bReloadActive",kBankFile,
                     "WorkBankUnloadInternal",0x11a2);
        if (unreferenced) {
            sub_0733ba0(&m->names,&bank->byName);
            mark729(m->bits[4],i,false);
        }
        if (bank->handle) {
            if (bank->state!=14) sub_072ee30(m,bank,false);
            else if (sub_0d10e80(bank->handle)) bank->handle=nullptr;
            if (bank->handle) continue;
        }
        if (!m->field_1b4 || bank->kind==5) sub_0734da0(m,bank);
        if (unreferenced) sub_07318e0(m,bank);
        else mark729(bits,i,false);
    }
}


// @func 0x00734480
bool MakeRoomInternal(BankManager729* m,I32 bytes) {
    if (!m->roots[1]) return false;
    U32 freeBytes=0,cached=0;
    sub_07331c0(m,&freeBytes);
    sub_0733130(m,&cached);
    if ((I32)(freeBytes+cached)<bytes) return false;
    AddrNode729* start=nullptr;
    U32 total=0,recover=0;
    for (auto* n=first729(m->addressRoot);n;n=next729(n)) {
        auto* b=n->bank;
        bool evict=b->kind==5 && !referenced729(b);
        if (!evict && b->kind!=1) {
            start=nullptr;
            total=recover=0;
            continue;
        }
        if (!start) start=n;
        total+=b->size;
        if (evict) recover+=b->size;
        if (total>=(U32)bytes) break;
    }
    if (total<(U32)bytes || !start) {
        start=first729(m->addressRoot);
        recover=bytes>(I32)freeBytes ? bytes-freeBytes : 0;
    }
    U32 recovered=0;
    while (start && recovered<recover) {
        auto* bank=start->bank;
        start=next729(start);
        if (bank->kind==5 && !referenced729(bank)) {
            recovered+=bank->size;
            sub_0731f00(m,bank,true);
        }
    }
    RECON_ASSERT(recovered>=recover,"uRecovered >= uUnrefRecoverSize",kBankFile,"MakeRoomInternal",0x15cb);
    return true;
}


// @func 0x0072f090
void sub_072f090(BankManager729* m) {
    if (!m->ready) return;
    ValidateMemoryIntegrity(m);
    if (sub_0d21420()) return;
    WorkBankUnloadInternal(m);
    sub_072f490(m);
    sub_072fee0(m);
    ValidateMemoryIntegrity(m);
}

// @func 0x0072f0e0
void sub_072f0e0(BankManager729* m) { sub_072f090(m); }

// @func 0x00735570
void sub_0735570() { sub_072f090(&g_162c0a0); }


// @func 0x00733810
I32 sub_0733810(BankManager729* m,U32 key,void** handle,U32* index,bool wait) {
    *handle=nullptr;
    *index=0;
    if (!key) return -18;
    auto it=m->table.Find(key);
    if (it.node==m->table.EndNode()) return -18;
    U32 slot=it.node->value.a;
    if (slot>=m->count) return -6;
    auto* b=m->banks+slot;
    if (b->handle==m->field_1c0) {
        if (!wait) return 1;
        for (I32 retry=0;retry<15 && b->handle==m->field_1c0;++retry) {
            sub_072f090(m);
            sub_0c823f0(1);
        }
        if (b->handle==m->field_1c0) return -18;
    }
    *handle=b->handle;
    *index=it.node->value.b;
    return 0;
}

// @func 0x007357b0
I32 sub_07357b0(U32 key,void** handle,U32* index,bool wait) {
    return sub_0733810(&g_162c0a0,key,handle,index,wait);
}


// @func 0x0072ea60
I32 sub_072ea60(BankManager729* m) {
    if (!m->ready) return m->error=-2;
    auto& context=at729<void*>(m,0xc0);
    auto& handle=at729<U32>(m,0xc8);
    auto drain=(I32(*)(U32))m->hooks[5];
    if (m->active && context) {
        U8 state=m->active->state;
        if (state>=2 && state<=11) {
            bool finish=true;
            if (state==2 || state==4) {
                I32 result=drain(handle);
                finish=context && (result>=0 || state!=2);
            }
            if (state==8) {
                auto* reads=&at729<U32>(m,0x120);
                for (int i=0;i<4;i++) if (reads[i]) ((void(*)(U32))m->hooks[4])(reads[i]);
                for (int i=0;i<4;i++) if (reads[i]) {
                    drain(reads[i]);
                    reads[i]=0;
                }
            }
            if (finish) {
                if (state!=11) ((void(*)(U32*,void*))m->hooks[1])(&handle,context);
                drain(handle);
                handle=0;
                context=nullptr;
            }
        }
    }
    while (sub_0d21420()) sub_0c823f0(33);
    void* replacement=m->field_1c0 ? sub_0d21500() : nullptr;
    for (U32 i=0;i<2;i++) {
        for (auto* n=first729(m->roots[i]);n;n=next729(n)) {
            auto* b=n->bank;
            if (!b) continue;
            if (b->handle==m->field_1c0) b->handle=replacement;
            if (!b->handle) continue;
            if (b->state==14) {
                while (!sub_0d10e80(b->handle)) sub_0c823f0(5);
                b->handle=nullptr;
            } else sub_072ee30(m,b,true);
        }
    }
    freePools729(m);
    return m->error=0;
}

// @func 0x00735560
I32 sub_0735560() { return sub_072ea60(&g_162c0a0); }

static void resizeFree729(BankManager729* m,U32 offset,U32 line) {
    auto* n=first729(m->roots[2]);
    auto* a=first729(m->addressRoot);
    if (!n || !a) {
        RECON_ASSERTF(false,"(pFreeNode != NULL) && (pAddrNode != NULL)",kBankFile,"WorkBankReloadInternal",line,"Fatal; unexpected null treap node pointers in sound bank loader!");
        return;
    }
    auto* b=n->bank;
    sub_0731330(&m->roots[2],n);
    sub_0735320(&m->addressRoot,a);
    b->memory=m->freeStart=(U8*)m->memory+offset;
    b->size=m->remaining=m->capacity-offset;
    b->id=~0u;
    b->field_9c=0;
    b->kind=1;
    linkSize729(m,2,b);
    linkAddress729(m,b);
}
static void resetLoad729(BankManager729* m,U32 i) {
    m->banks[i].kind=2;
    m->banks[i].state=1;
    mark729(m->bits[1],i);
    mark729(m->bits[3],i,false);
}


// @func 0x0072f490
void sub_072f490(BankManager729* m) {
    auto* bits=m->bits[0];
    if (!m->field_1b4 && (m->request || m->pending || m->releasing) && !m->active) {
        for (U32 i=firstBit729(bits);i<m->count;i=sub_0733570(bits,i))
            if (!test729(m->bits[2],i) && m->banks[i].kind!=1) sub_0731f00(m,m->banks+i,false);
        m->field_1b4=true;
    }
    if (m->field_1b4) {
        if (count729(m->bits[2])) return;
        m->field_1b1=m->field_1b2=false;
        if (m->pending) {
            m->held=true;
            m->pending=false;
            m->request=m->optionA || m->optionB;
            resizeFree729(m,(m->reserved+127)&~127u,0x1249);
        }
        if (m->releasing) {
            m->held=m->releasing=false;
            m->request=true;
            resizeFree729(m,0,0x1278);
        }
        if (m->request && (!m->held || m->optionA || m->optionB)) {
            m->request=false;
            for (U32 i=firstBit729(bits);i<m->count;i=sub_0733570(bits,i))
                if (m->banks[i].kind>=5 && m->banks[i].kind<=8) resetLoad729(m,i);
        }
        m->field_1b4=false;
        ValidateMemoryIntegrity(m);
    }
    if (!m->field_1b4 && m->field_1b1) {
        for (U32 i=firstBit729(bits);i<m->count;i=sub_0733570(bits,i)) {
            U8 kind=m->banks[i].kind;
            if (!test729(m->bits[2],i) && (kind==7 || (!m->field_1b2 && (kind==6 || kind==8))))
                resetLoad729(m,i);
        }
        m->field_1b1=m->field_1b2=false;
    }
}


// @func 0x00733dc0
bool sub_0733dc0(BankManager729* m) {
    auto& moving=at729<bool>(m,0x188);
    auto& source=at729<AddrNode729*>(m,0x190);
    auto& hole=at729<AddrNode729*>(m,0x198);
    auto& destination=at729<void*>(m,0x1a0);
    auto& gap=at729<void*>(m,0x1a8);
    if (moving) {
        if (sub_0d21420()) return false;
        ValidateMemoryIntegrity(m);
        void* handle=sub_0d21500();
        m->field_1c0=nullptr;
        moving=false;
        auto* b=source->bank;
        auto* block=hole->bank;
        b->handle=handle;
        sub_0735320(&m->addressRoot,source);
        sub_0735320(&m->addressRoot,hole);
        b->memory=destination;
        block->memory=gap;
        linkAddress729(m,b);
        linkAddress729(m,block);
        auto* left=previous729(&block->addr);
        auto* right=next729(&block->addr);
        if ((left && left->bank && left->bank->kind==1) || (right && right->bank && right->bank->kind==1)) {
            sub_0731330(&m->roots[2],&block->bySize);
            sub_0735320(&m->addressRoot,&block->addr);
            auto* address=(U8*)block->memory;
            merge729(m,address,block->size,left,right);
            block->memory=address;
            linkSize729(m,2,block);
            linkAddress729(m,block);
            ValidateMemoryIntegrity(m);
        }
    }
    auto* largest=m->roots[2];
    if (!largest) return true;
    while (largest->right) largest=largest->right;
    auto* big=largest->bank;
    if (big->size>=at729<U64>(m,0xd0)) return true;
    U32 best=~0u;
    Bank729* other=nullptr;
    auto* start=(U8*)big->memory;
    for (auto* n=previous729(largest);n;n=previous729(n)) {
        auto* p=(U8*)n->bank->memory;
        U32 distance=p>=start+big->size ? p-start-big->size : start-p-n->bank->size;
        if (distance<best) {
            best=distance;
            other=n->bank;
        }
    }
    if (!other) return true;
    auto* neighbor=other->memory>big->memory ? previous729(&other->addr) : next729(&other->addr);
    if (!neighbor || neighbor->bank==big || neighbor->bank->kind!=5 || !neighbor->bank->handle) return true;
    moving=true;
    source=neighbor;
    hole=&other->addr;
    auto* b=neighbor->bank;
    if (b->memory<other->memory) {
        destination=(U8*)b->memory+other->size;
        gap=b->memory;
    } else {
        destination=other->memory;
        gap=(U8*)other->memory+b->size;
    }
    m->field_1c0=b->handle;
    sub_0d211c0(b->memory,destination,m->field_1c0);
    return false;
}

struct Read729 {
    U32 id[4],offset[4],length[4];
    U64 actual[4];
    I32 result[4];
    U32 queued,completed;
};
using Poll729=bool(*)(U32,I32*,U64*);
static bool stream729(BankManager729* m,Bank729* b) {
    auto& reads=at729<Read729>(m,0x120);
    U64 total=at729<U64>(m,0xd0);
    auto poll=(Poll729)m->hooks[6];
    using Read=I32(*)(U32*,void*,void*,U32,U64);
    bool failed=false,complete=true,finished=false;
    for (auto r:reads.result) failed|=r<0;
    for (int i=0;i<4;i++) {
        finished=failed || reads.queued>=total;
        if (reads.id[i]) {
            if (poll(reads.id[i],&reads.result[i],&reads.actual[i])) {
                reads.completed+=reads.actual[i];
                reads.id[i]=0;
            } else {
                complete=false;
                if (reads.id[i]) continue;
            }
        }
        if (reads.result[i]<0) failed=finished=true;
        else if (reads.actual[i]!=reads.length[i]) {
            reads.result[i]=5;
            failed=finished=true;
        } else if (!finished) {
            U64 remain=total-reads.queued;
            reads.length[i]=remain<0x40000 ? remain : 0x40000;
            reads.offset[i]=reads.queued;
            reads.result[i]=((Read)m->hooks[2])(&reads.id[i],at729<void*>(m,0xc0),
                (U8*)b->memory+reads.queued,reads.queued,reads.length[i]);
            complete=false;
            reads.queued+=reads.length[i];
        }
    }
    if (!finished || !complete) return false;
    if (failed) {
        m->ioResult=5;
        for (auto r:reads.result) if (r<0) { m->ioResult=r; break; }
        b->state=10;
    } else b->state=9;
    return true;
}
static Bank729* fit729(BankManager729* m,I32 bytes) {
    Bank729* block=nullptr;
    auto* n=m->roots[2];
    while (n) {
        if (n->key.size<bytes) n=n->right;
        else {
            block=n->bank;
            n=n->left;
        }
    }
    return block;
}

// @func 0x0072fee0
void sub_072fee0(BankManager729* m) {
    if (m->field_1b4) return;
    auto& context=at729<void*>(m,0xc0);
    auto& id=at729<U32>(m,0xc8);
    auto& bytes=at729<U64>(m,0xd0);
    auto& result=m->ioResult;
    auto poll=(Poll729)m->hooks[6];
    U64 transferred;
    for (;;) {
        if (!m->active) {
            U32 i=firstBit729(m->bits[1]);
            if (i>=m->count) return;
            m->active=m->banks+i;
        }
        auto* b=m->active;
        switch (b->state) {
        case 1: {
            char name[138];
            strncpy(name,b->name,128);
            name[127]=0;
            if (m->held && m->optionA) strcpy(name+strlen(name),"-half");
            strcpy(name+strlen(name),".bnk");
            result=((I32(*)(U32*,void**,const char*))m->hooks[0])(&id,&context,name);
            if (result<0) context=nullptr;
            b->state=result<0 ? 10 : 2;
            continue;
        }
        case 2:
        case 4:
            if (!poll(id,&result,&transferred)) return;
            id=0;
            if (result<0) {
                if (b->state==2) context=nullptr;
                b->state=10;
            } else if (b->state==2) b->state=3;
            else {
                b->length=bytes;
                if (bytes>0x7fffff80) { result=-6; b->state=10; }
                else { b->kind=3; b->state=6; }
            }
            continue;
        case 3:
            result=((I32(*)(U32*,void*,U64*))m->hooks[3])(&id,context,&bytes);
            b->state=result<0 ? 10 : 4;
            continue;
        case 5:
            if (!sub_0733dc0(m)) return;
            if (!fit729(m,(b->length+127)&~127u)) { result=-11; b->state=10; }
            else { b->kind=3; b->state=6; }
            continue;
        case 6: {
            I32 size=(b->length+127)&~127u;
            auto* block=fit729(m,size);
            if (!block) {
                U32 total;
                sum729(m,&total,m->roots[2]);
                if ((I32)total>=size) { b->kind=3; b->state=5; }
                else if (MakeRoomInternal(m,size)) { b->kind=3; b->state=7; }
                else { result=-11; b->state=10; }
            } else {
                I32 code=AllocateBankMemoryInternal(m,b,block);
                if (code<0) { result=code; b->state=10; }
                else { b->kind=4; b->state=8; }
            }
            continue;
        }
        case 7:
            if (count729(m->bits[2])) return;
            b->kind=3;
            b->state=6;
            continue;
        case 8:
            if (!stream729(m,b)) return;
            continue;
        case 9:
            sub_07339a0(m,b,b->memory);
            result=b->handle ? 0 : -12;
            b->state=10;
            continue;
        case 10:
            b->state=context && ((I32(*)(U32*,void*))m->hooks[1])(&id,context)<0 ? 13 : 11;
            continue;
        case 11:
            if (context) {
                I32 code=0;
                if (!poll(id,&code,&transferred)) return;
                id=0;
                if (code<0) { b->state=13; break; }
                context=nullptr;
            }
            b->state=b->handle ? 12 : 13;
            break;
        }
        U32 slot=b-m->banks;
        if (b->state==12) {
            b->kind=5;
            if (slot<4096) mark729(m->bits[1],slot,false);
        } else {
            if (result>=0) result=-6;
            b->kind=result==-11 ? 7 : 8;
            if (result==-11 && slot<4096) mark729(m->bits[3],slot);
            sub_0734da0(m,b);
            m->field_1b2=true;
            if (!referenced729(b)) {
                if (member729(m->names,&b->byName)) sub_0733ba0(&m->names,&b->byName);
                if (slot<4096) mark729(m->bits[4],slot,false);
                sub_07318e0(m,b);
            }
        }
        memset(&m->active,0,0xd0);
    }
}
