// TU 940 (0x923830..0x923cfa, 8 functions), reconstructed by phys5.
// No source path string. Between composite-body.cpp and simple-probe.cpp
// in gamelib/ndphys. HavokInitMainThread installs the queue adapter's vtable
// 0x14e82f8 after library construction. Only the game overrides are here.
#include "unk/job.h"
#include "unk/startup.h"
#include "unk/render.h"     // worker index, counter allocation / notification
#include "unk/profiling.h"
#include "unk/ndphys.h"

Unk_JobHandle* g_16d8ab8;
Unk_JobNameRecord g_16d8ac0;

// INFERRED: stack storage at rsp+0x340, aligned with the job descriptor.
// UNRESOLVED: payload fields beyond the two dispatch keys.
struct alignas(64) Unk_940Job {
    uint8_t subtype;
    uint8_t type;
    uint8_t pad_02[0x100 - 2];
};

struct Unk_940QueueData {
    uint8_t pad_00[0x40];
    struct {
        uint8_t pad_00[0x14];
        int32_t count;
    } queues[26];
};
static_assert(offsetof(Unk_940QueueData, queues[25].count) == 0x2ac, "last queue count");

void sub_0923850(Unk_940Queue* queue);

// @func 0x00923830
static void HavokWorkerNdiJobEntry(uint64_t)
{
    sub_0923850(g_16982c0.field_4d8);
}

// @func 0x00923850
void sub_0923850(Unk_940Queue* queue)
{
    sub_0c69540();
    Unk_940Job job;
    Unk_940QueueData scratch;
    int32_t status = -1;
    for (;;) {
        // A handler may already have returned the next job in the same buffer.
        if (status != 0)
            status = sub_0e33750(queue, &job, 1);

        Unk_940QueueData* data = sub_0e335b0(queue, &scratch);
        bool pending = false;
        for (const auto& q : data->queues) {
            if (q.count > 0) {
                pending = true;
                break;
            }
        }

        if (pending && (int64_t)__atomic_load_n(&g_16d8ab8->field_20, __ATOMIC_RELAXED) <= 4) {
            Unk_JobHandle* counter = g_16d8ab8;
            int64_t value = (int64_t)__sync_add_and_fetch(&counter->field_20, uint64_t(1));
            sub_0c6a820(counter, value);
            sub_0e33600(queue, data);

            Unk_JobDesc desc = {};
            desc.field_00 = HavokWorkerNdiJobEntry;
            desc.field_10[0] = (uint64_t)g_16d8ab8;
            desc.field_38 = 0x10;
            sub_0c6ad30(&desc, 1, nullptr, "", 0, "", 3, 0x3f);
        } else {
            sub_0e33600(queue, data);
            if (!pending && status != 0)
                return;
        }
        if (status != 0)
            continue;

        const uint8_t type = job.type;
        static ProfileNugget dynamics(7, (void*)"Dynamics");
        static ProfileNugget collide(7, (void*)"Collide");
        static ProfileNugget destruction(7, (void*)"Destruction");
        Unk_ProfileMarker* marker = nullptr;
        switch (job.type) {
        case 0:  marker = sub_0a86590(&dynamics); break;
        case 1:
        case 17: marker = sub_0a86590(&collide); break;
        case 13: marker = sub_0a86590(&destruction); break;
        }
        // Handler table pointer at +0x158 in each 0x20-byte record [V 0x923897].
        using Handler = int32_t (*)(Unk_940Queue*, Unk_940Job*);
        const Handler* handlers;
        __builtin_memcpy(&handlers, (const uint8_t*)queue + 0x158 + 0x20 * type, sizeof(handlers));
        status = handlers[job.subtype](queue, &job);
        sub_0a86600(marker);
    }
}

// @func 0x00923c30
void sub_0923c30(Unk_940Queue* queue)
{
    g_16d8ab8 = sub_0c6a5e0("", 0, "", 0);
    sub_0923850(queue);
    sub_0c6b090(g_16d8ab8, 0, 0);
}

// The game overrides both queue slots to force mode 1.
// @func 0x00923c70
int32_t Unk_940Queue::vf_20(Unk_940Job* previous, Unk_940Job* next, int32_t)
{
    return Unk_HkJobQueue::vf_20(previous, next, 1);
}

// @func 0x00923c80
int32_t Unk_940Queue::vf_28(uint32_t a, uint32_t b, Unk_940Job* next, int32_t)
{
    return Unk_HkJobQueue::vf_28(a, b, next, 1);
}

// The complete destructor tails to the library base (0xe33170).
// The deleting variant uses the inherited TLS heap operator delete.
// @func 0x00923c90 sym=_ZN12Unk_940QueueD1Ev
// @func 0x00923ca0 sym=_ZN12Unk_940QueueD0Ev
Unk_940Queue::~Unk_940Queue()
{
}

// @func 0x00923ce0
void sub_0923ce0()
{
    sub_0002570(&g_16d8ac0, "HavokWorkerNdiJobEntry", HavokWorkerNdiJobEntry);
}
