// Reconstruction of TU 655 (0x671be0..0x671e01, 2 functions).
// No source-path string is attributed to this TU.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x00671be0
// Called once by SystemInit.  Hands three static buffers to sub_0c844c0
// (msg.cpp), binds an object to each of the 27 message channels (0..0x1a) with
// sub_0c84490 (msg.cpp), then passes the same buffer block to sub_0bedad0.
// Original name UNRESOLVED.
void sub_0671be0(void)
{
    Unk_671be0_bufs bufs;            // [rbp-0x40]
    bufs.field_00 = g_1601b90;
    bufs.field_08 = 0x1800;
    bufs.field_10 = g_1603390;
    bufs.field_18 = 0x1800;
    bufs.field_20 = g_1604b90;
    bufs.field_28 = 0x4000;
    sub_0c844c0(&bufs);

    sub_0c84490(0x00, &g_153d948);
    sub_0c84490(0x01, &g_16018e0);
    sub_0c84490(0x02, &g_153d948);
    sub_0c84490(0x03, &g_153d948);
    sub_0c84490(0x04, &g_153d948);
    sub_0c84490(0x05, &g_153d948);
    sub_0c84490(0x06, &g_1601900);
    sub_0c84490(0x07, &g_1601920);
    sub_0c84490(0x08, &g_1601940);
    sub_0c84490(0x09, &g_1601960);
    sub_0c84490(0x0a, &g_1601980);
    sub_0c84490(0x0b, &g_16019a0);
    sub_0c84490(0x0c, &g_16019c0);
    sub_0c84490(0x0d, &g_16019e0);
    sub_0c84490(0x0e, &g_1601a00);
    sub_0c84490(0x0f, &g_1601a20);
    sub_0c84490(0x10, &g_1601a40);
    sub_0c84490(0x11, &g_1601a60);
    sub_0c84490(0x12, &g_1601a80);
    sub_0c84490(0x13, &g_1601aa0);
    sub_0c84490(0x14, &g_1601ac0);
    sub_0c84490(0x15, &g_1601ae0);
    sub_0c84490(0x16, &g_1601b00);
    sub_0c84490(0x17, &g_1601b20);
    sub_0c84490(0x18, &g_1601b40);
    sub_0c84490(0x19, &g_1601b60);
    sub_0c84490(0x1a, &g_1601b80);

    sub_0bedad0(&bufs);
}

// @func 0x00671e00
// Empty function (single 'ret').  SystemInit calls it when 'noredis' is not on
// the command line and g_153d930.field_15 is 0.  Original name UNRESOLVED.
void sub_0671e00(void)
{
}
