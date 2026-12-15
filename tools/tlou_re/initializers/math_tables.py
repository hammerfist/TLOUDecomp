"""Two independently generated lookup tables. No data input."""
import struct
from decimal import Decimal, localcontext


def blowfish():
    """Generate Blowfish P and S arrays from the fractional hex digits of pi."""
    with localcontext() as ctx:
        ctx.prec = 10100
        # Chudnovsky recurrence, ~14 digits per term.
        coeff, series = 1, Decimal(13591409)
        for k in range(1, 730):
            coeff = -coeff * (6*k-5) * (2*k-1) * (6*k-1) / (Decimal(10939058860032000)*k**3)
            series += coeff * (13591409+545140134*k)
        pi = Decimal(426880)*Decimal(10005).sqrt()/series
        frac = pi - 3
        words = []
        for _ in range(18 + 4*256):
            frac *= 1 << 32
            words.append(int(frac))
            frac -= words[-1]
    return {0x1152bc0: struct.pack("<18I", *words[:18]), 0x1151bc0: struct.pack("<1024I", *words[18:])}


def packed_speed():
    """Linear first 7 steps then geometric progression to a million."""
    words = [0]
    for i in range(1, 256):
        value = i / 100 if i <= 7 else .07 * (1e6 / .07) ** ((i - 7) / 248)
        bits, = struct.unpack("<I", struct.pack("<f", value))
        words.append((bits - 0x3b800000) >> 12)
    return struct.pack("<256H", *words)
