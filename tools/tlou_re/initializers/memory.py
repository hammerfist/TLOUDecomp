"""Memory context budgets inferred from memory-map.cpp and TUs 371-373."""
from struct import pack, pack_into

# Entries are ordered for the runtime allocator. Contexts 2-4 partition capacity,
# contexts 5-8 subdivide the budgets of IDs 2, 3, 7 and 10 respectively.
_CONTEXTS = {
    2: (1, 2, 3,),
    3: (4, 5, 6, 7,),
    4: (8, 9, 10,),
    5: (20, 21, 103, 107, 40, 65, 74, 75, 76, 81, 82, 83, 84, 85, 86, 64, 116, 122, 60, 79, 78,
        80, 110, 48, 49, 61, 69, 72, 70, 71, 73, 108, 109, 106, 104, 87, 88, 115, 33, 124, 121,
        41, 42, 43, 100, 99, 98, 97, 101, 102, 95, 113, 96, 36, 37, 34, 35, 54, 55, 57, 56, 62,
        63, 93, 92, 47, 66, 137, 90, 91, 38, 125, 126, 114, 50, 51, 44, 45, 46, 53, 111, 117,
        118, 119, 67, 68, 22, 24, 25, 127, 129, 130, 26, 27, 28, 52, 32, 120, 143, 128, 11, 12,),
    6: (23, 131, 132, 133, 134, 135, 136, 123, 142, 13, 14,),
    7: (19, 139, 140, 141, 15, 16,),
    8: (145, 146, 147, 89, 39, 29, 30, 31, 105, 149, 150, 151, 152, 148, 148, 148, 154, 155, 17,
        18,),
}

# Alignment overrides in bytes. ID 148 is a three-buffer allocation.
_ALIGNMENTS = {
    1: (11, 12, 13, 14, 15, 16,),
    16: (33, 38, 42, 43, 45, 46, 48, 49, 51, 53, 63, 66, 69, 70, 71, 72, 73, 75, 80, 85, 87, 92,
        96, 97, 99, 100, 106, 108, 111, 117, 118, 119, 121, 125, 126, 139, 142,),
    16384: (88,),
    65536: (148,),
    1048576: (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 22, 23, 24, 25, 26, 27, 28, 101, 127, 129, 130,
        131, 134, 140, 141,),
}

# Shared capacities in KiB grouped by size. Leave the balancing allocations
# (IDs 3, 7, 10, 12, 133, 16, 18) to be calculated after variant changes.
_KIB = {
    0: (8, 9, 11, 13, 15, 50, 56, 62, 115,),
    1: (120,),
    8: (28, 52, 53,),
    9: (75,),
    10: (65, 85,),
    11: (55,),
    40: (122,),
    48: (45,),
    64: (44, 86,),
    100: (114,),
    116: (34,),
    122: (64,),
    128: (43, 96, 149,),
    130: (87,),
    134: (108,),
    145: (121,),
    160: (40, 63,),
    166: (48,),
    171: (47,),
    200: (61, 66,),
    204: (117,),
    212: (33,),
    228: (37,),
    232: (92,),
    238: (78,),
    255: (70,),
    256: (95, 103,),
    260: (137,),
    300: (73,),
    335: (21,),
    400: (97, 109,),
    409: (104,),
    424: (124,),
    456: (106,),
    492: (35,),
    510: (71,),
    512: (41, 42, 51, 111, 123,),
    600: (69,),
    705: (14,),
    800: (72, 116,),
    822: (93,),
    1024: (25, 27, 31, 74, 91, 105, 119, 139, 145, 146,),
    1152: (49,),
    1200: (54,),
    1312: (113,),
    1321: (32,),
    1792: (102,),
    2048: (23, 26, 30, 38, 82, 90, 142,),
    2176: (83,),
    3072: (60,),
    3572: (80,),
    3584: (89,),
    4352: (46,),
    5120: (36, 68, 76,),
    5712: (98,),
    6660: (118,),
    8192: (5, 57, 81, 143,),
    10000: (126,),
    10240: (127, 150, 154,),
    10800: (99,),
    12200: (110,),
    15360: (29, 141,),
    16384: (20, 22, 147,),
    17168: (107,),
    20480: (1,),
    20856: (84,),
    22400: (39,),
    25600: (24, 148,),
    32768: (79, 151,),
    33920: (88,),
    38912: (17,),
    43120: (132,),
    51200: (155,),
    57344: (6,),
    65536: (19, 100, 125,),
    92160: (101,),
    130072: (128,),
    131072: (4,),
    147456: (140,),
    172032: (152,),
    185344: (129,),
    260096: (131,),
    262144: (136,),
    376832: (135,),
    530432: (67,),
    670720: (130,),
    1028096: (134,),
}


def recipe(address):
    # Context 2 total and ID 2 allocation, in MiB.
    profiles = {0x14a58c0: (4608, 2000), 0x14a6b80: (4608, 1848), 0x151a4f0: (5082, 1874)}
    if address not in profiles:
        return _other(address)
    total, first = profiles[address]
    capacity = {identifier: size for size, ids in _KIB.items() for identifier in ids}
    capacity[2] = first * 1024
    if address == 0x14a6b80:
        capacity.update({109: 380, 88: 23920, 100: 1024, 101: 1024, 93: 802,
                         118: 5560, 128: 128*1024, 136: 236*1024})
    if address == 0x151a4f0:
        capacity[128] = 1048
    if address != 0x14a58c0:
        capacity[132] = 130*1024
    for context, limit, balance in ((2, total, 3), (3, 512, 7), (4, 768, 10)):
        capacity[balance] = limit*1024 - sum(capacity[i] for i in _CONTEXTS[context] if i != balance)
    for context, parent, balance in ((5, 2, 12), (6, 3, 133), (7, 7, 16), (8, 10, 18)):
        capacity[balance] = capacity[parent] - sum(capacity[i] for i in _CONTEXTS[context] if i != balance)
    alignment = {identifier: n for n, ids in _ALIGNMENTS.items() for identifier in ids}
    # Description references at +24 are supplied by the common relocation pass.
    rows = (pack("<IIQQ8x", i, context, capacity[i]*1024, alignment.get(i, 128))
            for context, ids in _CONTEXTS.items() for i in ids)
    return b"".join(rows) + pack("<IIQQ8x", 0, 0, 0, 1)


def _settings(address):
    # Repeated control settings use the same parameter defaults (menu-control.h).
    if address == 0x151b7f8:
        size, params = 288, (0x58,)
        ones = (*range(0x14,0x55,16), 0xa0, 0xb0, 0xd0, 0xf8, 0x10c)
    elif address == 0x151b918:
        size, params, ones = 128, (0x20,), (0x18,)
    elif address in (0x151b998, 0x151bc90):
        size = 760
        params = (8, 0x58, 0xb8, 0xf8, 0x130, 0x178, 0x1a8, 0x1d8, 0x220, 0x2b0)
        ones = (0xb0, 0x174, 0x214, 0x264, 0x27c, 0x2ec)
    elif address == 0x151bf88:
        size, params, ones = 152, (0x20,0x68), (0xc,0x1c)
    else:
        return None
    data = bytearray(size)
    for delta in params:
        pack_into("<i4xif", data, delta + 0x1c, -1, -1, 1)
    for offset in ones:
        pack_into("<f", data, offset, 1)
    if address == 0x151b7f8:
        pack_into("<i", data, 0xdc, -1)
    return bytes(data)


def _other(address):
    if address in (0x151a138, 0x151dbf8):
        return pack("<8xi12x", -1)
    if address == 0x151dbe0:
        return pack("<5i4x", *([-1]*5))
    if address == 0x151a1c8:
        return pack("<i4x4f", -1, 1, .1, .1, .1)
    if address == 0x151a350:
        return pack("<204xi4xf", -1, 10)
    if address == 0x151a430:
        return pack("<f12xI20xI92xf", 10, 1, 2, 1.5)
    if address == 0x151a218:
        # Unk_EngineConfig, TU 329, with external name and two gear curves.
        idle = 750
        thresholds = (idle, 1680, 2460, 3300, idle, 1500, 2000, 3000)
        curve = (1396.198, -660.236, -1168.805)
        params = (.1,.4,1000,6000,0,1200,200,-150,-25,.05,-.4,1,.75,.85,.65,.85,1,.2,1,-.08,.15,1)
        shift = 1709165825
        sounds = (232648857,0,0,1897604098,2644968464,1817966012,2238645158)
        attach = (1328053447,1328053447,3877833514)
        return pack("<8x34f12I24x", idle,*thresholds,*curve,*params,shift,*sounds,*attach,2)
    return _settings(address)
