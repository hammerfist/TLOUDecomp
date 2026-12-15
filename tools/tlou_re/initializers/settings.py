"""Observed field defaults. Pointer slots are populated by the relocation pass."""
import math
import struct


def _fields(size, *fields):
    data = bytearray(size)
    for offset, fmt, *values in fields:
        struct.pack_into('<' + fmt, data, offset, *values)
    return bytes(data)


def recipe(address):
    if address == 0x108cd20:
        # Audio voice role at +12, alternate selector at +16.
        rows = [(base + i, base == 110) for base in (10, 20, 30, 50, 110) for i in range(3)]
        rows += [(40, False), (60, False)]
        return b''.join(struct.pack('<12xI?3x', role, alt) for role, alt in rows) + bytes(12)
    if address == 0x1520560:  # capture settings
        return _fields(48, (0, '2B', 1, 1), (36, '3i', -1, -1, -1))
    if address in (0x15205a8, 0x1520680):
        # Boxable type descriptors.
        fields = (240, 15, 16) if address == 0x15205a8 else (24, 16, 4)
        return _fields(40, (16, '3I', *fields))
    if address == 0x1520620:
        return _fields(72, (0, 'f', 1))
    if address == 0x15206d4:
        return struct.pack('<6f', *(0.3, 0.05)*2, 0.3, 1)
    if address == 0x1520728:
        return _fields(40, (8, 'f', 1000))
    if address == 0x1520754:  # AI search settings
        return _fields(76, (8, 'i6f', -1, 5, 0.9, 20, 7, 3.5, 7),
                       (36, 'I4f', 40, 800, 6000, 3, 8), (68, 'B', 1))
    if address == 0x15207a0:  # nav settings
        enabled = (24, 28, 32, 33, 53, 54, 57, 58, 59, 117, 118, 119)
        return _fields(192, *((i, 'B', 1) for i in enabled),
                       (16, 'f', 1), (36, 'I', 431), (68, '2I', 44, 69),
                       (84, 'f', 0.5), (100, 'i', -1), (144, 'f', 3), (152, 'f', 0.25))
    if address == 0x1520870:  # navigation distances, thousandth precision
        return struct.pack('<9f4x', *(round(math.sqrt(i), 3) for i in (0, 1, 2, 4, 5, 8, 10, 13, 17)))
    if address == 0x1520930:
        return _fields(80, (0, 'I', 400), (8, 'I', 48), (32, '2I', 1, 1))
    if address == 0x15209c4:
        x, z = -12.342, -13.041
        return struct.pack('<I8f', 1, 30, 0.01, x, 0.5, z, x, 0.15, z)
    if address == 0x1520a18:  # physics tunables
        return struct.pack('<21f', 2, .06, .1, 0, .1, 0, 0, 1, 1.5, .05,
                           5.5, .5, .05, 10, 10, .07, .5, .5, .03, .1, 1)
    if address in (0x1520b50, 0x1520b80):
        return _fields(48 if address == 0x1520b50 else 15424, (0, '?', True))
    if address == 0x15247c0:
        return bytes(40)
    if address == 0x15247e8:
        return _fields(64, (8, 'i', -1))
    if address == 0x15248e8:
        return _fields(24, (0, 'i', 5))
    if address == 0x1524a48:
        return _fields(24, (0, '?', True), (8, 'fI', 10, 1))
    if address == 0x1524a70:
        return _fields(240, (196, 'i', -1))
    if address == 0x1524c08:
        return _fields(200, (1, '2B', 1, 1))
    if address == 0x1524cd0:
        return _fields(64, (0, 'q', -1))
    if address == 0x1524d10:
        return _fields(328, (260, 'f', 1))
    if address == 0x1525030:  # camera settings
        return _fields(192, (8, '6f', 1, 1, -1, 0, 1, 1),
                       (33, '?', True), (37, '4B', 1, 1, 1, 1),
                       (44, 'f', 0.08), (51, '?', True), (64, 'f', 70), (176, '?', True))
    return None
