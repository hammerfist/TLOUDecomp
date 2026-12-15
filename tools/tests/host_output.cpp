#include <stdio.h>
extern "C" int puts(const char*);

extern "C" int probe() {
    if (printf("%s", "") != 0) return __LINE__;
    if (printf("%d %c %.1f", 27, 0, 0.5) != 8) return __LINE__;
    if (printf("%2047d", 3) != 2047) return __LINE__;
    if (printf("%02048d", 4) != 2048) return __LINE__;
    if (printf("%02049d", 5) != -1) return __LINE__;  // mapping failure
    if (printf("%02050d", 6) != -1) return __LINE__;  // write failure
    if (printf("stop") != -1) return __LINE__;        // no progress
    if (puts("line") < 0 || puts("") < 0) return __LINE__;
    if (puts("stop") != -1) return __LINE__;
    return 0;
}
