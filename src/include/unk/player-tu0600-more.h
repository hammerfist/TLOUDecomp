#pragma once
#include "unk/game-cover.h"

namespace CoverEnvDetail {
using Ref = Unk_CoverApRef;
using Vec = Unk_Vec4;
using List = Unk_CoverList<Ref>;
using Pointers = Unk_CoverList<const void*>;
struct Chain : Unk_CoverPtrList16 {
    U32 index;
    bool loop;
};
struct Data {
    struct Job {
        alignas(16) U8 bytes[0xd0];
        bool active;
        Unk_CastJob* get() { return reinterpret_cast<Unk_CastJob*>(bytes); }
    } jobs[3];
    Ref main[16], near[4], npc[4];
    List covers, close, actors;
    Vec pos, origin, left, right;
    bool valid;
};
static_assert(offsetof(Data, covers)==0xa20 && offsetof(Data, valid)==0xa90, "environment layout");
inline Data& data(Unk_CoverEnvOwner* c) { return *reinterpret_cast<Data*>(c); }

class Collector : public Unk_CoverApCollector {
public:
    Vec pos, dir, origin, left, right;
    Collector(List* l, const Vec& p, const Vec& d): Unk_CoverApCollector(l), pos(p), dir(d) {}
    void AddCover(const Ref& ref) override;
    void vf_18(const Unk_CoverList<Unk_CoverApProbeHit>* hits, const Vec* pOrigin) override;
};
}
void sub_0606aa0(Unk_CoverEnvOwner* c);
void sub_0606dd0(Unk_CoverEnvOwner* self, Unk_ProcessHandle h, void* direction);
void sub_0606ff0(Unk_CoverEnvOwner* self, Unk_ProcessHandle h, void* p);
void sub_0607160(Unk_CoverEnvOwner* c, Unk_CastJob* job, U32 unused, const Unk_Vec4* dir);
void sub_06072d0(Unk_CoverEnvOwner* c, Unk_CastJob* job);
void sub_0607370(Unk_CoverEnvOwner* c, CoverEnvDetail::List* list);
void sub_0607530(Unk_CoverEnvOwner* c, Unk_ProcessHandle h);
void sub_0607930(const CoverEnvDetail::List* covers, const Unk_Vec4& pos);
bool GatherLinkedCovers(CoverEnvDetail::Pointers* linked, const CoverEnvDetail::List* covers, int direction);
Unk_Vec4 sub_0608030(const CoverEnvDetail::Chain* chain, const Unk_Vec4& pos, float distance);
void sub_06082c0(CoverEnvDetail::Chain* chain, const CoverEnvDetail::List* covers, const Unk_Vec4& pos);
