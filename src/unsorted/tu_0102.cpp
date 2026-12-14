// TU 102. Action-pack lookup, creation and spawner login hooks.
// IDs and property keys are verified. Most property names remain unknown.
#include "unk/assert.h"
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/level.h"
#include "unk/nav.h"
#include "unk/ndlib-util.h"
#include "unk/script.h"

Unk_NavControl* sub_08693c0(const Unk_NavCharacter*);
bool sub_00c7c50(Unk_ActionPack*, Character*, float*);
Locator sub_0795d20(const EntitySpawner*);
void sub_08738d0(const EntitySpawner*, const char*, ...);
void* sub_0bc4cb0(U32,bool);
float sub_1085fb0(float,I32,I32);
U32 sub_0108ac0(U32);
struct Unk_InteractSettings;
extern Unk_InteractSettings g_1644ad0;
I32 g_156f9e0;
void operator delete(void*) noexcept;

template<class T> static T& packField(const void* p, int off)
{
    return *(T*)((U8*)p+off);
}

// @func 0x000909e0
Unk_ActionPack* sub_00909e0(Character* n, const Unk_Vec4* pos, float radius)
{
    if (radius < 0)
        return nullptr;
    auto nav = sub_08693c0((Unk_NavCharacter*)n);
    if (!nav)
        return nullptr;
    auto parent = packField<BoundFrame>(n,0xd0).GetParentSpace();
    Unk_Vec4 local(UnkQ_InvRotate(parent->m_rot.m,pos->m-parent->m_pos.m));
    Unk_ActionPack* packs[10];
    U32 count = nav->sub_089f550(local,Unk_ActionPack::kCinematicActionPack,packs,10,radius);
    Unk_Vec4 offset(_mm_set1_ps(packField<float>(nav,0x24)));
    RECON_ASSERT(packField<void*>(n,0xf30), "m_pConfiguration", ".\\game/ai/agent/npc.h",
                 "GetConfiguration",0x304);
    float score = 0, nearest = 3.40282347e+38f;
    Unk_ActionPack* result = nullptr;
    for (U32 i=0; i<count; ++i) {
        if (!sub_00c7c50(packs[i],n,&score))
            continue;
        auto d = sub_0878610(packs[i],offset).m-pos->m;
        auto sq = _mm_cvtss_f32(UnkV_Dot3(d,d));
        if (sq < nearest) {
            nearest = sq;
            result = packs[i];
        }
    }
    return result;
}

static const void* lookupPack(U32 id)
{
    return sub_0bc4d50(id,sub_01b0e70(&g_151a138)->field_00,nullptr);
}

// @func 0x00090bf0
const Unk_CapDef* sub_0090bf0(StringId32 id)
{
    return (const Unk_CapDef*)lookupPack(id);
}

// @func 0x00090c20
const Unk_TapAnimName* sub_0090c20(StringId32 id)
{
    return (const Unk_TapAnimName*)lookupPack(id);
}

// @func 0x00090c50
const Unk_TapAnimSet* sub_0090c50(StringId32 id)
{
    return (const Unk_TapAnimSet*)lookupPack(id);
}

// @func 0x00090c80
const void* sub_0090c80(const TraversalActionPack* pack)
{
    return pack ? lookupPack(packField<U32>(pack,0x190)) : nullptr;
}

// Same perch layout as TU 103.
class Unk_ActionPack_147e830 : public Unk_ActionPack
{
public:
    Unk_ActionPack_147e830(const BoundFrame& frame, class Level* pLevel);
    virtual ~Unk_ActionPack_147e830();
    virtual void vf_20();
    virtual Unk_Vec4 vf_70() const;
    virtual void vf_e0(const uint32_t* p);
    float sub_0092b00(const Unk_Vec4* pPos);
    void sub_0092c10(uint32_t v);
    uint32_t field_b8;
};

struct PackChunk {
    virtual ~PackChunk();
    virtual Unk_NavMesh* mesh();
    virtual Unk_ActionPack* pack();
    virtual void* cover();
    Unk_LoginChunk* next = nullptr;
    EntitySpawner* owner;
    Unk_ActionPack* value;
};
struct CoverChunk {
    virtual ~CoverChunk();
    virtual Unk_NavMesh* mesh();
    virtual Unk_ActionPack* pack();
    virtual void* cover();
    Unk_LoginChunk* next = nullptr;
    EntitySpawner* owner;
    Locator loc;
    U32 parentId;
    U32 type;
};
static_assert(sizeof(PackChunk)==0x20 && sizeof(CoverChunk)==0x50,"login nodes");

// @func 0x00092a10 sym=_ZN9PackChunkD2Ev
PackChunk::~PackChunk() {}

// @func 0x00092a20 sym=_ZN9PackChunkD0Ev
// deleting destructor

// @func 0x00092a30
Unk_NavMesh* PackChunk::mesh() { return nullptr; }

// @func 0x00092a40
Unk_ActionPack* PackChunk::pack() { return value; }

// @func 0x00092a50
void* PackChunk::cover() { return nullptr; }

// @func 0x00092a60
Unk_ActionPack* CoverChunk::pack() { return nullptr; }

// @func 0x00092a70 sym=_ZN10CoverChunkD2Ev
CoverChunk::~CoverChunk() {}

// @func 0x00092a80 sym=_ZN10CoverChunkD0Ev
// deleting destructor

// @func 0x00092a90
void* CoverChunk::cover() { return &loc; }
Unk_NavMesh* CoverChunk::mesh() { return nullptr; } // shares 0x92a30

static void attachPack(EntitySpawner* s, Unk_ActionPack* ap)
{
    auto node = new PackChunk;
    node->owner = s;
    node->value = ap;
    AddLoginChunk(s->m_pParent,(Unk_LoginChunk*)node);
}

struct Properties102 {
    Unk_EntityDbTable* db;
    U32 id(U32 key,U32 fallback=0) const {
        auto p = sub_079ea80(db,key);
        return p ? sub_079eba0(p,&fallback) : fallback;
    }
    bool flag(U32 key,bool fallback=false) const {
        auto p = sub_079ea80(db,key);
        return p ? sub_079eb50(p,&fallback) : fallback;
    }
    float number(U32 key,float fallback=0) const {
        auto p = sub_079ea80(db,key);
        return p ? sub_079ebe0(p,&fallback) : fallback;
    }
};

static const char* levelName(Level* p)
{
    return (const char*)p+0x34;
}
static bool registerPack(Level* level, Unk_ActionPack* pack, bool clear)
{
    Unk_ApRegisterParams params;
    params.pLevel = level;
    if (clear)
        params.field_0c = 0;
    params.m_offset = pack->m_offset;
    return pack->TryRegisterSelf(params);
}

void sub_0090cc0(EntitySpawner*,U32,U32);

// @func 0x00092630
void sub_0092630(EntitySpawner* s, U32 type, U32 mutex)
{
    s->m_flags |= 0x100;
    auto level = s->m_pLevel;
    if (!level)
        return;
    auto loc = sub_0795d20(s);
    BoundFrame frame(loc,Unk_Binding());
    Properties102 props{s->m_pProps};
    switch (type) {
    case 0x72716375: case 0x2bc6af21: case 0x012db58a:
    case 0x1c3d8e7d: case 0xb2574254: case 0xe8dda35a:
        sub_0090cc0(s,type,mutex);
        break;
    case 0x53460a43: {
        auto pack = new Unk_TurretActionPack(frame,level);
        pack->field_b0 = s->m_nameId;
        s->m_pLoginData = pack;
        break;
    }
    case 0x8e0d77d7: {
        auto pack = new Unk_ActionPack_147e830(frame,level);
        pack->field_b0 = s->m_nameId;
        if (props.db)
            pack->sub_0092c10(props.id(0xb219cc3c));
        pack->field_b4_3 = 0;
        s->m_pLoginData = pack;
        if (s->m_pParent)
            attachPack(s,pack);
        else if (!registerPack(level,pack,false))
            sub_08738d0(s,"Action Pack \"%s\" can not register with a nav mesh in level %s.\n",
                        s->m_name,levelName(level));
        break;
    }
    case 0x8ce4827b: {
        if (!s->m_pParent) {
            sub_08738d0(s,"CoverActionPack spawner %s parent spawner is invalid (in level %s)\n",
                        s->m_name,levelName(level));
            break;
        }
        U32 index;
        switch (props.id(0xe2cc28ed)) {
        case 0x8b80fba7: index=0; break;
        case 0x1a232347: index=1; break;
        case 0x343ca1d7: index=2; break;
        case 0x23086384: index=3; break;
        case 0x23c53c21: index=4; break;
        default: return;
        }
        auto node = new CoverChunk;
        node->owner = s;
        node->loc = s->m_loc;
        node->parentId = s->m_pParent->m_nameId;
        node->type = index;
        AddLoginChunk(s->m_pParent,(Unk_LoginChunk*)node);
        break;
    }
    default:
        sub_08738d0(s,"RegisterActionPack: spawner %s unknown ActionPack type '%s'!\n",s->m_name,"");
    }
}

// @func 0x00092a00
void sub_0092a00(EntitySpawner* s, U32 type)
{
    sub_0092630(s,type,0);
}

static Unk_Vec4 vec102(const void* def, int off)
{
    auto xyz = &packField<float>(def,off);
    return _mm_setr_ps(xyz[0],xyz[1],xyz[2],xyz[1]);
}
static void reverseFrame(BoundFrame& f)
{
    f.m_loc.m_rot = UnkQ_Mul(f.m_loc.m_rot.m,_mm_setr_ps(0,1,0,0));
}
static void moveFrame(BoundFrame& f, __m128 offset, bool reverse)
{
    auto loc = f.GetLocatorWs();
    Unk_Vec4 pos(loc.m_pos.m+UnkQ_Rotate(loc.m_rot.m,offset));
    if (reverse)
        reverseFrame(f);
    f.sub_0a7c000(pos);
}
static U32 factionMask(const Unk_EntityDbTable* db)
{
    if (!db)
        return 0;
    U32 mask = 0;
    for (auto r=sub_079eae0(db,0x38b89420); r != sub_079eb30(db) && r->m_key==0x38b89420; ++r) {
        if (!r->m_pValue)
            continue;
        U32 fallback = 0;
        U8 index = g_1645f10.sub_07ce710(sub_079eba0(r->m_pValue,&fallback));
        if (index != 0xff)
            mask |= 1u << (index&31);
    }
    if (mask & 0xc00)
        mask |= 0xc00;
    return mask ? mask : 0xffffffff;
}

static U8 traversalKind(U32 type, __m128 v, float y)
{
    switch (type) {
    case 0x012db58a: return v[1] < 0 ? 2 : 1;
    case 0x2bc6af21: return 0;
    case 0x72716375:
        if (v[1] > .5f)
            return v[1]+__builtin_fabsf(y) > 2.4f ? 8 : 7;
        return v[1] > -.5f ? 10 : 9;
    case 0xe8dda35a: {
        float slope = v[2] == 0 ? 3.40282347e+38f : v[1]/v[2];
        if (slope >= 1.f/3)
            return v[1] > 2.4f ? 5 : 4;
        return slope <= -1.f/3 ? 3 : 6;
    }
    default: return 3;
    }
}

static void pairPack(EntitySpawner* s, U32 type, U32& mutex)
{
    if (!mutex)
        mutex = sub_0be8750(0x7206744a,g_156f9e0++,true);
    sub_0092630(s,type,mutex);
}

// @func 0x00090cc0
// Traversal and cinematic packs may describe a pair. The second pass gets a
// mutex id so it can reverse the frame without recursively spawning a third.
void sub_0090cc0(EntitySpawner* s, U32 type, U32 mutex)
{
    auto level = s->m_pLevel;
    if (!level)
        return;
    auto loc = sub_0795d20(s);
    BoundFrame frame(loc,Unk_Binding());
    Properties102 props{s->m_pProps};
    U32 key = 0;
    switch (type) {
    case 0xb2574254: key = 0x6e5ca26b; break;
    case 0x1c3d8e7d: key = 0xcec340db; break;
    case 0x72716375: case 0x2bc6af21: case 0xe8dda35a: case 0x012db58a:
        key = 0x73d273ec;
        break;
    }
    U32 id = props.db ? props.id(key,props.id(0x25666a68)) : 0;
    if (!id) {
        sub_08738d0(s,"Action pack definition missing 'type' or 'script' tag in spawner '%s'\n",s->m_name);
        return;
    }
    if (!key)
        return;
    bool flag3 = props.flag(0x909f05dc);
    bool dynamic = props.flag(0x94568f43);
    bool mirror = props.flag(0x50f36ca3);
    float angle = props.number(0x3cc35875);
    bool paired = mutex != 0;
    bool direct = false;
    Unk_ActionPack* pack;
    auto def = lookupPack(id);
    if (type == 0xb2574254) {
        if (!def) {
            sub_08738d0(s,"Spawner \"%s,\" CinematicActionPack type \"%s\" is undefined! (DC::CineActionPackDef lookup failed)\n",
                        s->m_name,"");
            return;
        }
        if (mutex) {
            id = packField<U32>(def,0x28);
            def = lookupPack(id);
        }
        direct = packField<bool>(def,0x1a);
        Unk_CapSpawnInfo info = {};
        info.m_pLevel = level;
        info.m_defId = id;
        info.field_8c = props.flag(0x4b5159de,packField<bool>(def,0x24));
        packField<float>(&info,0x84) = props.number(0xc24dd734,packField<float>(def,0x1c));
        info.m_usageTime = props.number(0x99932532,packField<float>(def,0x20));
        info.field_8d = props.flag(0x1f95ed31,packField<bool>(def,0x25));
        info.field_8e = props.flag(0xbc6055a8,packField<bool>(def,0x26));
        info.field_8f = props.flag(0xd974a590,packField<bool>(def,0x27));
        info.field_90 = props.flag(0x43d29d85,packField<bool>(def,0x19));
        info.m_mutexNameId = props.id(0x399f7a6b);
        if (mutex) {
            info.m_mutexNameId = mutex;
            reverseFrame(frame);
        } else if (packField<U32>(def,0x28)) {
            pairPack(s,type,info.m_mutexNameId);
            paired = true;
        }
        info.m_frame = frame;
        info.m_offset = vec102(def,0x2c);
        info.m_spawnerId = s->m_nameId;
        pack = new CinematicActionPack(info);
    } else {
        const bool fixed = type == 0x1c3d8e7d;
        if (!def) {
            sub_08738d0(s,"TAP \"%s\" type \"%s\" is undefined (%s)\n",s->m_name,"",
                        fixed ? "DC::TraversalActionPackDef lookup failed" : "DC::VarTapTable lookup failed");
            return;
        }
        Unk_TapSpawnInfo info;
        __builtin_memset(&info,0,sizeof(info));
        info.field_50 = id;
        info.m_mutexNameId = props.id(0x399f7a6b);
        info.m_spawnerId = s->m_nameId;
        info.m_flag0 = props.flag(0x644efd30);
        auto mode = sub_0bc4cb0(props.id(0xea570736),false);
        info.m_flag11 = mode && packField<U32>(mode,4)==9;
        info.field_6c = fixed ? packField<float>(def,0x14) : props.number(0xd7c83899);
        if (fixed) {
            info.m_offset = vec102(def,0x18);
            info.field_30 = vec102(def,0x24);
            info.m_usageTime = packField<float>(def,0x38);
            if (props.flag(0xe41c5dfc)) {
                if (mutex)
                    reverseFrame(frame);
                else
                    pairPack(s,type,info.m_mutexNameId);
                paired = true;
            }
        } else {
            __m128 move = _mm_setzero_ps();
            if (type == 0x012db58a) {
                auto p = sub_079ea80(props.db,0x12c25f8e);
                I32 fallback = 1;
                I32 steps = p ? sub_079eb40(p,&fallback) : fallback;
                move[1] = steps*.3f;
                if (steps < 0) {
                    moveFrame(frame,move,false);
                    move[1] = -move[1];
                }
            } else {
                move[2] = props.number(0x9586358c);
                move[1] = props.number(0x438447fb);
            }
            if (angle != 0) {
                float half = angle*.0174532924f*.5f;
                float sn = sub_1085fb0(half,0,0);
                auto q = _mm_setr_ps(sn,0,0,sub_1085fb0(half,1,0));
                q *= UnkV_RsqrtNR(UnkV_Dot3(q,q));
                auto flipped = UnkQ_Mul(frame.m_loc.m_rot.m,_mm_setr_ps(0,0,1,0));
                frame.m_loc.m_rot = UnkQ_Mul(flipped,q);
            }
            if (!mutex && !dynamic && (__builtin_fabsf(move[0]) < packField<float>(def,0x24) ||
                                       __builtin_fabsf(move[1]) < packField<float>(def,0x28) ||
                                       __builtin_fabsf(move[2]) < packField<float>(def,0x2c)))
                sub_08738d0(s,"TAP \"%s\" is below minimum size for type = \"%s\"\n",s->m_name,"");
            if (info.m_flag11 && move[1] < 0) {
                moveFrame(frame,move,true);
                move[1] = -move[1];
            }
            info.m_offset = vec102(def,0xc);
            info.field_40 = vec102(def,0x18);
            info.field_30 = info.field_40.m + move;
            if (!info.m_flag11 && props.flag(0xe41c5dfc)) {
                if (mutex) {
                    moveFrame(frame,move,true);
                    move[1] = -move[1];
                    if (mirror) {
                        auto flip = _mm_setr_ps(-1,1,-1,1);
                        info.field_30 = (move+info.m_offset.m)*flip;
                        info.m_offset = info.field_40.m*flip;
                    } else
                        info.field_30 = move+info.field_40.m;
                    info.m_mutexNameId = mutex;
                } else
                    pairPack(s,type,info.m_mutexNameId);
                paired = true;
            }
            info.m_usageTime = packField<float>(def,0x3c);
        }

        auto base = sub_0795d20(s);
        auto ws = frame.GetLocatorWs();
        info.m_loc.m_pos = UnkQ_InvRotate(base.m_rot.m,ws.m_pos.m-base.m_pos.m);
        info.m_loc.m_rot = UnkQ_Mul(UnkQ_Conj(base.m_rot.m),ws.m_rot.m);
        auto v = info.field_30.m;
        if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v))) == 0)
            sub_08738d0(s,"TAP \"%s\" move vector is zero for type = \"%s\"\n",
                        s->m_name,fixed ? packField<const char*>(def,0) : "");
        if (fixed) {
            info.field_64 = packField<U8>(def,0x10);
            info.m_flag1 = packField<bool>(def,0x34);
        } else {
            auto delta = info.field_30.m-info.m_offset.m;
            bool down = __builtin_fabsf(delta[1]) < .01f ? !mutex : delta[1] <= 0;
            info.m_flag2 = type == 0xe8dda35a && !down;
            info.m_flag3 = type == 0xe8dda35a && down;
            info.m_flag5 = type == 0x012db58a && !down;
            info.m_flag6 = type == 0x012db58a && down;
            info.m_flag7 = type == 0x2bc6af21;
            info.m_flag8 = type == 0x72716375 && !down;
            info.m_flag9 = type == 0x72716375 && down;
            info.field_64 = traversalKind(type,delta,info.m_offset.m[1]);
            info.m_flag1 = props.flag(0x73283326);
        }
        info.field_65 = 0xff;
        if (id == 0xc1f3ade7)
            info.field_64 = 12;
        info.field_5c = factionMask(s->m_pProps);
        if (auto overrideId = sub_0108ac0(props.id(0x99ee1f18)))
            info.field_64 = overrideId;
        pack = new TraversalActionPack(frame,level,info);
        if (info.m_flag11 || props.flag(0x596a7259))
            packField<U8>(pack,0x1a4) &= ~2;
    }
    pack->field_b4_3 = flag3;
    if (!mutex && paired) {
        auto other = (Unk_ActionPack*)s->m_pLoginData;
        pack->vf_48(other);
        other->vf_48(pack);
    }
    s->m_pLoginData = pack;
    if (s->m_pParent)
        attachPack(s,pack);
    else if (!dynamic || !s->m_processType) {
        bool ok = direct ? RegisterSelf(pack,level,0) : registerPack(level,pack,true);
        if (pack->m_type != Unk_ActionPack::kCoverActionPack && !ok &&
            (packField<bool>(&g_1644ad0,0xb) || s->m_processType != 0xe3dd71f4))
            sub_08737d0("'%s' register failed in %s\n",s->m_name,levelName(level));
    }
}
