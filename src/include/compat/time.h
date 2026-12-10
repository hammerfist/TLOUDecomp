#ifndef COMPAT_TIME_H
#define COMPAT_TIME_H
// Minimal <time.h>: standard C declarations only (see README.md).  Added by render-1 for
// screen-shot.cpp; struct tm field offsets match the reads at 0xba1cf7..0xba1d07.

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef long time_t;

struct tm {
    int tm_sec;
    int tm_min;
    int tm_hour;
    int tm_mday;
    int tm_mon;
    int tm_year;
    int tm_wday;
    int tm_yday;
    int tm_isdst;
};

time_t     time(time_t *t);
struct tm *gmtime(const time_t *t);

#ifdef __cplusplus
}
#endif

#endif // COMPAT_TIME_H
