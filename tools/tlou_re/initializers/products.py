"""Regional product records and shared wet effect settings."""
from struct import pack, pack_into


def product(index):
    # The five disc and four download titles have separate product records.
    titles = (552, 556, 557, 554, 559, 553, 558, 555, 560)
    title = titles[index]
    region = 'UEEJHUEJH'[index]
    markets = {'U': 1, 'E': 2, 'J': 0, 'H': 4}
    locale_masks = (0x30003, 0x1c1cff, 0xc001, 0x101, 0x2201,
                    0x30003, 0x1cdcff, 0x101, 0x2201)
    disc = index < 5
    product_id = f'CUSA{title:05d}'
    shared_id = 'CUSA00556' if title == 557 else product_id
    content_id = 'CUSA00552' if disc else product_id
    path = '/dev_hdd0/game/'
    record = bytearray(464)
    def field(offset, text):
        record[offset:offset+len(text)] = text.encode('ascii')
    field(0, product_id)
    record[12] = int(title == 556 or not disc)
    field(16, f'{region}P9000-{content_id}_00')
    field(36, path + product_id + 'DATA2/USRDIR')
    field(164, path + shared_id + '/USRDIR')
    field(292, shared_id)
    field(302, path + product_id + '/USRDIR')
    pack_into('<II', record, 432, locale_masks[index], markets[region])
    # Relocations at 440 and 448 are installed separately.
    pack_into('<II', record, 456, 1, 0 if disc else 8)
    return bytes(record)


def wet_segments():
    # TU 164 and the four human variants pass eleven pairs to sub_0a35dd0.
    # Each pair has a UV rectangle and a trailing mode.
    record = bytearray(320)
    pos = 0

    def strip(points, left, right, levels):
        nonlocal pos
        for a, b, top, bottom in zip(points, points[1:], levels, levels[1:]):
            pack_into('<II4fI', record, pos, a, b, left, top, right, bottom, 2)
            pos += 28
    levels = (0, .28, .48, .56)
    strip(range(4, 8), .4, .7, levels)
    strip(range(7, 11), 0, .38, levels)
    strip((10, 11), 0, .7, (.56, .86))
    strip((12, 0, 1), .8, 1, (.5, .75, 1))
    strip((13, 1, 2), .8, 1, (0, .2, .48))
    return bytes(record)


def recipe(address):
    if 0x1518570 <= address <= 0x15193f0 and (address - 0x1518570) % 464 == 0:
        return product((address - 0x1518570) // 464)
    if 0x1519ae0 <= address <= 0x1519fe0 and (address - 0x1519ae0) % 320 == 0:
        return wet_segments()[:308 if address == 0x1519fe0 else 320]
    if address == 0x15181c0:
        # Single-player sysmodule registrations, with a sentinel.
        modules = (6, 149, 169, 180, 133, 142, 139, 138, 141, 140, 25, 157,
                   181, 26, 176, 178, 176, 162, 168, 157, 164, 182, 173, 215)
        return b''.join(pack('<I20x', module) for module in modules) + bytes(24)
    if address == 0x1518480:
        return pack('<72xI4x', 512)
    if address == 0x15184d0:
        return pack('<If12xf4xff4xf', 5, 1, 2000, .1, 2, .75)
    if address == 0x1518510:
        return pack('<40x5i20x', *([-1] * 5))
    if address == 0x15195e8:
        return pack('<24xI20x', 3408822400)
    if address == 0x1519870:
        return b''.join(pack('<8xI4x', i) for i in range(6)) + bytes(16)
    if address == 0x1519a60:
        return pack('<16xI4xf40xII', 5, -2, 1, 1)
