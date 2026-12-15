"""Algorithms for group 1 numeric initializers. No game files required."""
from struct import pack


def numeric(address):
    if address in (0x108aed0, 0x108aed4):
        return pack('<f', 300 if address == 0x108aed0 else 1)
    if 0x108aee0 <= address < 0x108af60 and address % 16 == 0:
        first = ((address - 0x108aee0) // 2) % 16
        return pack('<8H', *range(first, first + 8))
    if address == 0x108afa0:
        return bytes(1)
    if address == 0x108b5c0:
        # Speaker matching tests each preferred slot first.
        return pack('<16I', 0,1,2,3, 1,0,2,3, 2,1,0,3, 3,1,2,0)
    if address == 0x108e120:
        return pack('<i', 2863488)  # startup.h
    if address == 0x10ac890:
        return pack('<I', 0xd1061f2d)  # game-ai.h
    if address == 0x10cc3f0:
        # Front and back profiles followed by six cross-face quads.
        indices = []
        for face in (0, 10):
            for quad in [(0,1,8,7), (1,2,8,1), (8,2,3,9)]:
                indices.extend(face+i for i in quad)
        for a,b in [(0,7), (7,9), (9,3), (3,4), (4,5), (5,6)]:
            indices.extend((a,b,b+10,a+10))
        return pack('<48i', *indices)
    if address == 0x10cc4b0:
        return pack('<8i', *range(8))
    if address == 0x10d5f80:
        return pack('<8I', *(1 << i for i in range(1,9)))
    return None
