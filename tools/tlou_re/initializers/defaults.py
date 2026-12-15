from struct import pack


def _draw_state(test):
    # Unk_NgenDrawState in unk/render.h, same stencil operations on both faces.
    flags = (0, 255, 255, 255) if test == 7 else (1, 192, 255, 0)
    face = (1, 1, 1, test)
    return pack('<4B8I4B16x', *flags, *face, *face, 1, 1, 1, 0)


def _opaque(*colors):
    return b''.join(pack('<4f', *rgb, 1) for rgb in colors)


def recipe(address):
    if address == 0x1525260:
        # Unk_Prefetcher, no active entry and Init flag set at 0x738.
        return pack('<i1844xB87x', -1, 1)
    if address == 0x1525E08:
        settings = pack('<8I4xf16x', 30, 3, 8, 8, 1, 1, 20, 4, 1)
        colors = ((0, 255, 0), (128, 255, 128), (192, 192, 255), (0, 0, 255))
        palette = pack('<I', len(colors)) + b''.join(pack('<4B', 255, *c) for c in colors)
        return settings + palette + pack('<20If7xB', *range(0, 200, 10), 35, 1)
    if address == 0x153BDD8:
        # Camera cubic polynomial coefficients in descending order.
        smoothstep = (-2, 3, 0, 0)
        square = (0, 1, 0, 0)
        ease_out = (0, -1, 2, 0)
        return pack('<20f', *smoothstep, 2, -3, 0, 1, *square, 0, -1, 0, 1, *ease_out)
    if address == 0x153BE28:
        return pack('<8f128x', 0, 1, -2, 1, -1, 1, 1, 0)
    if address in (0x153D5E0, 0x153D618, 0x153D650):
        state = _draw_state({0x153D5E0: 7, 0x153D618: 2, 0x153D650: 5}[address])
        if address == 0x153D650:
            state += pack('<80x??22x', True, True)
        return state
    if address == 0x153D958:
        # Startup TSC frequency, followed by grayscale and primary debug colors.
        gray = [(v, v, v) for v in (1, 0.5, 0.25, 0)]
        return pack('<Q', 3_000_000) + _opaque(*gray, (1, 0, 0), (0, 0, 1), (0, 1, 0))
    if address == 0x153D9D0:
        return _opaque((0, 1, 1), (1, 0, 1))
    if address == 0x153D9F0:
        return _opaque((1, 1, 0), (1, 0.5, 0)) + pack('<4f', -1024, -1024, -1024, 1)
    if address in (0x1525DA8, 0x1525DC0, 0x1525DD8):
        return pack('<i12xi4x', -1, -1) + (bytes(24) if address == 0x1525DD8 else b'')
    return {
        0x1525C90: pack('<QQ72x', 256, 8192),
        0x1525D60: pack('<16x3I44x', 96, 13, 16),
        0x1525EB0: pack('<8xi52x', -1),
        0x1525EF0: pack('<4xf72x??70x', 1, True, True),
        0x1525F88: pack('<20xI8xI4x', 10, 1),
        0x1526220: pack('<2f112x', 1, 1),
        0x153D900: pack('<8xq8x', -1),
        0x153D928: pack('<2I', 0, 16),
        0x153D930: pack('<f12x??6x', 1, True, True),
        0x1550120: pack('<28x4f4x', 1, 1, 1, 1),
        0x1555E18: pack('<16xq', -1),
    }.get(address)
