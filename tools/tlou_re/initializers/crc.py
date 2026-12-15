from struct import pack

def crc32_table(reflected):
    polynomial = 0xedb88320 if reflected else 0x04c11db7
    values = []
    for byte in range(256):
        crc = byte if reflected else byte << 24
        for _ in range(8):
            if reflected:
                crc = (crc >> 1) ^ (polynomial if crc & 1 else 0)
            else:
                crc = ((crc << 1) & 0xffffffff) ^ (polynomial if crc & 0x80000000 else 0)
        values.append(crc)
    return pack('<256I', *values)
