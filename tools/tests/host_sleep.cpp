// Host sleep provider through the recovered thread wrappers.
extern int sub_0c823e0(unsigned);
extern void sub_0c823f0(unsigned);
extern "C" int sceKernelUsleep(unsigned);

extern "C" int probe() {
    if (sceKernelUsleep(0)) return __LINE__;
    if (sceKernelUsleep(1)) return __LINE__;
    sub_0c823f0(1234);
    if (sub_0c823e0(5)) return __LINE__;
    if (sceKernelUsleep(~0u)) return __LINE__;
    if (sub_0c823e0(1) != -4) return __LINE__;
    return 0;
}
