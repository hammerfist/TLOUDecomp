using Size = __SIZE_TYPE__;
extern "C" long time(long*);
extern "C" int usleep(unsigned);
extern "C" void* malloc(Size);
extern "C" void free(void*);
extern "C" int* __error();

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

extern "C" int probe() {
    long seconds = 123;
    CHECK(*__error() == 0);
    CHECK(time(&seconds) == 4294967300L && seconds == 4294967300L);
    CHECK(time(nullptr) == -2);
    CHECK(time(&seconds) == -1 && seconds == 4294967300L);
    CHECK(*__error() == 22);
    CHECK(usleep(250) == 0 && usleep(1) == -1);
    CHECK(*__error() == 4);
    free(nullptr);
    CHECK(!malloc(~Size(0)) && *__error() == 12);
    char* a = static_cast<char*>(malloc(0));
    char* b = static_cast<char*>(malloc(4097));
    CHECK(a && b && a != b);
    CHECK(((reinterpret_cast<Size>(a) | reinterpret_cast<Size>(b)) % 16) == 0);
    b[0] = 4;
    b[4096] = 6;
    free(a);
    CHECK(b[0] == 4 && b[4096] == 6);
    free(b);
    CHECK(!malloc(23));
    return 0;
}
