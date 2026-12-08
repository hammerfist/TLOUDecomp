# compat headers

Minimal, project-written C library declarations used to compile reconstructed
code freestanding for `x86_64-scei-ps4`. They declare standard C / POSIX
functions with their standard signatures, which the game imports from the
system `libc.prx`. **No Sony SDK headers are used or may be added here.**

`stddef.h`, `stdint.h`, `stdarg.h`, `stdbool.h` and `x86intrin.h` come from
clang's own resource directory.
