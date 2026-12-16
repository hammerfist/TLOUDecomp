// Private user-event adapter probe. Keep the opaque buffer intentionally unaligned.
extern "C" {
int sceKernelCreateEqueue(void**, const char*);
int sceKernelDeleteEqueue(void*);
int sceKernelAddUserEvent(void*, int);
int sceKernelDeleteUserEvent(void*, int);
int sceKernelTriggerUserEvent(void*, int, void*);
int sceKernelWaitEqueue(void*, void*, int, int*, unsigned*);
unsigned long sceKernelGetEventId(const void*);
int sceKernelGetEventFilter(const void*);
unsigned long sceKernelGetEventData(const void*);
void* sceKernelGetEventUserData(const void*);
}
#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)
extern "C" int probe() {
    void* a = nullptr;
    void* b = nullptr;
    CHECK(!sceKernelCreateEqueue(&a,"first") && a);
    CHECK(!sceKernelCreateEqueue(&b,"second") && b && a != b);
    char bytes[66] = {};
    char* event = bytes + 1;
    bytes[65] = 4;
    int count = 42;
    unsigned us = 0;
    CHECK(sceKernelWaitEqueue(a,event,0,&count,&us) != 0);
    CHECK(unsigned(sceKernelWaitEqueue(a,event,1,&count,&us)) == 0x8002003c && !count);
    us = 100;
    CHECK(unsigned(sceKernelWaitEqueue(b,event,1,&count,&us)) == 0x8002003c && !count);
    CHECK(sceKernelTriggerUserEvent(a,8,b) != 0);
    CHECK(!sceKernelAddUserEvent(a,8) && !sceKernelAddUserEvent(a,7));
    CHECK(sceKernelAddUserEvent(a,8) != 0);
    CHECK(!sceKernelAddUserEvent(a,6) && !sceKernelAddUserEvent(b,8));
    CHECK(!sceKernelTriggerUserEvent(a,8,nullptr));
    CHECK(!sceKernelTriggerUserEvent(a,6,b));
    CHECK(!sceKernelTriggerUserEvent(a,7,a));
    CHECK(!sceKernelTriggerUserEvent(a,8,b));
    CHECK(!sceKernelDeleteUserEvent(a,6));
    CHECK(!sceKernelWaitEqueue(a,event,2,&count,nullptr) && count == 2);
    CHECK(sceKernelGetEventId(event) == 8 && sceKernelGetEventId(event+32) == 7);
    CHECK(sceKernelGetEventUserData(event) == b && sceKernelGetEventUserData(event+32) == a);
    CHECK(sceKernelGetEventFilter(event) == -11 && !sceKernelGetEventData(event));
    CHECK(!bytes[0] && bytes[65] == 4);
    us = 0;
    CHECK(sceKernelWaitEqueue(b,event,1,&count,&us) && !count);
    CHECK(!sceKernelTriggerUserEvent(a,7,b) && !sceKernelTriggerUserEvent(a,8,b));
    CHECK(!sceKernelWaitEqueue(a,event,1,&count,&us) && count == 1 && sceKernelGetEventId(event)==7);
    CHECK(!sceKernelWaitEqueue(a,event,1,&count,&us) && count == 1 && sceKernelGetEventId(event)==8);
    CHECK(sceKernelWaitEqueue(a,event,1,&count,&us) && !count);
    CHECK(!sceKernelDeleteEqueue(a) && sceKernelDeleteEqueue(a));
    CHECK(sceKernelTriggerUserEvent(a,8,b) != 0);
    CHECK(!sceKernelTriggerUserEvent(b,8,b) && !sceKernelDeleteEqueue(b));
    return 0;
}
