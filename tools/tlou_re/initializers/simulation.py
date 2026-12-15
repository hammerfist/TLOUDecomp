"""Typed defaults for network settings, wetness, physics and debug state."""
import struct


def _wet_links():
    # Unk_WetRectLink. Two mirrored branches meet at point 4.
    def link(a, b, x, y, u, v):
        return struct.pack('<II4fI', a, b, x, y, u, v, 2)

    for i, x in ((0, .5), (2, 0)):
        yield link(i, i+1, x, 0, x+.5, .22)
        yield link(i+1, 4, x, .22, x+.5, .5)
    yield link(4, 5, 0, .5, 1, .74)
    for i, j, x, u, narrow in ((6, 10, .73, 1, 1), (8, 11, 0, .3, .2)):
        yield link(i, i+1, x, .48, u, .91)
        yield link(j, i, x, .48, narrow, .655)
    yield link(5, 5, .25, .5, .75, .87)
    yield link(12, 12, .37, .86, .75, 1)


def recipe(address):
    if address == 0x14e8410:
        # sub_0935790 returns this descriptor list. Name pointers are relocated.
        limits = {2: (2560, 0), 3: (1024, 0), 4: (0, 200), 5: (32, 0)}
        return b''.join(struct.pack('<I12xii', i, *limits.get(i, (-1, -1)))
                        for i in range(24))
    if address == 0x151f734:
        options = bytearray(248)
        for offset in (0x14, 0x18, 0x60, 0x98, 0xa0, 0xa4, 0xc0, 0xc4, 0xd0, 0xec, 0xf0):
            struct.pack_into('<i', options, offset, -1)
        for offset in (0x93, *range(0xa8, 0xad), 0xb6, 0xcd):
            options[offset] = 1
        # The last pair are the range and angle in net-character-event-handler.cpp.
        struct.pack_into('<f4x4fi3f', options, 0x30, 10, 4, 1, .3, 1.5, 60, .25, 15, 45)
        options[0x80] = 1
        return bytes(options)
    if address == 0x15200f0:
        return b''.join(_wet_links())
    if address == 0x1520288:
        # Observer module ID from TU 536.
        return struct.pack('<24xI20x', 0x8d5d43f6)
    if address == 0x15202c0:
        return struct.pack('<7i', 0, 2, 4, 5, 7, 8, 6)
    if address == 0x1520474:
        return struct.pack('<7xBB3xB11x4f4x', 1, 1, 1, 10, 15, 1.5, 1)
    if address == 0x15204a0:
        return struct.pack('<16xi36xi4x', -1, -1)
    if address == 0x1520504:
        return struct.pack('<9f', .5, 2.15, 4, 2000, 1, 6, 80, -32, 0)
    return None
