"""Preserve non-destructive VEX sources on Unicorn's x86-64 backend.

Some versions use the old destination for the first source of VEX.128
instructions. Stage that source before execution when safe. If the other
source aliases the destination, evaluate the corresponding register-only
SSE operation on two scratch registers in a separate Unicorn instance.
Immediate packed shifts also use that instance because their destination
is encoded in VEX.vvvv and Unicorn can overwrite the input register.
"""
import re
import threading

# Restrict the lowering to operations with an equivalent two-operand form.
# No FMA, masked writes, implicit operands, branches or memory operations.
_BINARY = re.compile(
    r"v(?:(?:add|sub|mul|div|max|min|addsub|hadd|hsub|and|andn|or|xor|unpck[hl]|shuf)[ps][sd]"
    r"|cmp[a-z0-9_]*[ps][sd]|movs[sd]|mov[lh]p[sd]|mov[lh][hl]ps|cvtss2sd|cvtsd2ss"
    r"|(?:sqrt|rsqrt|rcp|round)s[sd]|blendp[sd]|insertps|dpp[sd]"
    r"|p(?:add|sub|adds|subs|addus|subus|avg|mulh|mulhu|mull|mul|mulu|sign|hadd|hsub)[bwdq]+"
    r"|pinsr[bdqw]"
    r"|p(?:max|min)[su][bwd]|p(?:and|andn|or|xor|shufb|blendw|maddwd|maddubsw|sad[bw]+)"
    r"|p(?:unpck[hl]|cmpgt|cmpeq|packss|packus)[bwdq]+)")
_SHIFT = re.compile(r"vps(?:[lr]l(?:[wdq]|dq)|ra[wd])")
_XMM = re.compile(r"xmm([0-9]|1[0-5])")


def candidate(mnemonic, operands):
    if not mnemonic.startswith("v") or not operands.startswith("xmm"):
        return None
    parts = operands.split(", ")
    if len(parts) < 3 or not _XMM.fullmatch(parts[0]) or not _XMM.fullmatch(parts[1]):
        return None
    dst, src = int(parts[0][3:]), int(parts[1][3:])
    if _SHIFT.fullmatch(mnemonic):
        immediate = parts[2].startswith("0x") or parts[2].isdigit()
        return dst, src, immediate or parts[2] == parts[0]
    if dst == src or not (_BINARY.fullmatch(mnemonic) or mnemonic in ("vcvtsi2ss", "vcvtsi2sd")):
        return None
    return dst, src, parts[2] == parts[0]


def legacy(code):
    """Lower register-register VEX map 1/2/3 to the fixed xmm0,xmm1 pair."""
    if code[0] == 0xc5:
        mode, flags, offset = 1, code[1], 2
    elif code[0] == 0xc4:
        mode, flags, offset = code[1] & 31, code[2], 3
    else:
        return None
    if (flags & 4 or mode not in (1, 2, 3) or len(code) not in (offset+2, offset+3)
            or code[offset+1] & 0xc0 != 0xc0):
        return None
    opcode = code[offset]
    if mode == 1 and opcode == 0xc2 and (len(code) != offset+3 or code[-1] > 7):
        return None  # extended AVX comparison predicates have no SSE equivalent
    prefix = (b"", b"\x66", b"\xf3", b"\xf2")[flags & 3]
    table = (b"", b"\x0f", b"\x0f\x38", b"\x0f\x3a")[mode]
    # Immediate shifts use ModRM.reg as an opcode extension and ModRM.r/m
    # as the input. Preserve the extension and shift the copy in xmm0.
    if mode == 1 and opcode in (0x71, 0x72, 0x73):
        if prefix != b"\x66" or len(code) != offset + 3:
            return None
        return prefix + table + bytes((opcode, code[offset+1] & 0xf8, code[-1]))
    # The register-only alternate MOVSS/MOVSD encoding reverses ModRM.
    if mode == 1 and opcode == 0x11:
        opcode = 0x10
    return prefix + table + bytes((opcode, 0xc1)) + code[offset+2:]


_local = threading.local()


def evaluate(side, code, left, right):
    """Use the same floating-point implementation and carry over MXCSR."""
    U, X = side.U, side.X
    if not hasattr(_local, "uc"):
        uc = U.Uc(U.UC_ARCH_X86, U.UC_MODE_64)
        uc.mem_map(0x10000, 0x10000)
        _local.uc, _local.programs = uc, {}
    uc, programs = _local.uc, _local.programs
    if code not in programs:
        if len(programs) >= 4096:
            return False
        address = 0x10000 + 16 * len(programs)
        uc.mem_write(address, code)
        programs[code] = address
    address = programs[code]
    uc.reg_write(X.UC_X86_REG_XMM0, left)
    uc.reg_write(X.UC_X86_REG_XMM1, right)
    uc.reg_write(X.UC_X86_REG_MXCSR, side.uc.reg_read(X.UC_X86_REG_MXCSR))
    try:
        # Keep the stop address outside the instruction cache. Stopping at
        # each helper's end showed steady private memory growth under
        # Windows Unicorn 2.1.4 even with one repeated instruction. Count
        # limits execution to one instruction and the RIP check below
        # independently verifies the exact end of that instruction.
        uc.emu_start(address, 0x20000, count=1)
    except U.UcError:
        del _local.uc
        return False
    if uc.reg_read(X.UC_X86_REG_RIP) != address + len(code):
        return False
    side.uc.reg_write(X.UC_X86_REG_MXCSR, uc.reg_read(X.UC_X86_REG_MXCSR))
    return uc.reg_read(X.UC_X86_REG_XMM0)


def execute(uc, address, size, data):
    side, mnemonic, (dst, src, overlap), length = data
    left = uc.reg_read(side.XMM[src])
    if not overlap:
        uc.reg_write(side.YMM[dst], left)
        return
    code = legacy(bytes(uc.mem_read(address, length)))
    result = False if code is None else evaluate(side, code, left, uc.reg_read(side.XMM[dst]))
    if result is False:
        side.ctx.end = ("unemulated", mnemonic)
        uc.emu_stop()
        return
    uc.reg_write(getattr(side.X, f"UC_X86_REG_YMM{dst}"), result)
    uc.reg_write(side.R["rip"], address+length)
