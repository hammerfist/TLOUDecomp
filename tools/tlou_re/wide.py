"""Bit-preserving AVX operations on Unicorn's x86-64 backend.

Only VEX-encoded operations are handled. Decode the live instruction before
using a hook, including when a compiled section contains interleaved data.
All data accesses use the harness's normal mapping and observation rules.
"""
from __future__ import annotations

MOVES = {"vmovups", "vmovupd", "vmovdqu", "vmovaps", "vmovapd", "vmovdqa"}
ALIGNED = {"vmovaps", "vmovapd", "vmovdqa"}
BINARY = {
    **dict.fromkeys(("vxorps", "vxorpd", "vpxor"), int.__xor__),
    **dict.fromkeys(("vorps", "vorpd", "vpor"), int.__or__),
    **dict.fromkeys(("vandps", "vandpd", "vpand"), int.__and__),
    **dict.fromkeys(("vandnps", "vandnpd", "vpandn"), lambda a, b: ~a & b),
}
INSERT = {"vinsertf128", "vinserti128"}
PERMUTE_HALVES = {"vperm2f128", "vperm2i128"}
EXTRACT = {"vextractf128", "vextracti128"}
CLEAR = {"vzeroupper", "vzeroall"}
BROADCAST = {"vbroadcastss": 4, "vbroadcastsd": 8, "vbroadcastf128": 16}
BLEND = {"vblendvps": 32, "vblendvpd": 64, "vpblendvb": 8}
TEST = {"vtestps": 32, "vtestpd": 64, "vptest": 1}
CONSTANT_COMPARE = {"vcmptrueps", "vcmpfalseps"}
BOTH_WIDTHS = BROADCAST.keys() | BLEND.keys() | TEST.keys() | CONSTANT_COMPARE | {"vpalignr"}
SUPPORTED = MOVES | BINARY.keys() | INSERT | EXTRACT | PERMUTE_HALVES | BOTH_WIDTHS
MASK = (1 << 64) - 1
LOW = (1 << 128) - 1


def check(mnemonic, operands):
    if "zmm" in operands or ("ymm" in operands and mnemonic not in SUPPORTED):
        from .emu import Unsupported
        raise Unsupported("256-bit AVX operation outside supported subset: " + mnemonic)


def install(side):
    """Handle broadcasts at either width. VEX.128 writes kill the upper lane."""
    side.wide = {}
    use_ymm = any("ymm" in operands for _, _, _, operands in side.vectors)
    for address, length, mnemonic, operands in side.vectors:
        check(mnemonic, operands)
        if mnemonic in BOTH_WIDTHS or (use_ymm and (
                "ymm" in operands or mnemonic in CLEAR
                or (mnemonic.startswith("v") and operands.startswith("xmm")))):
            side.wide[address] = (length, mnemonic)
            side.uc.hook_add(side.U.UC_HOOK_CODE, execute, side, address, address)


def decode(side, address):
    from . import abi
    length, name = side.wide[address]
    code = side.read(address, length)
    if not code or code[0] not in (0xc4, 0xc5):
        return None
    if address not in side.lane_cache:
        ins = next(abi.make_decoder().disasm(code, address), None)
        side.lane_cache[address] = code, ins
    saved, ins = side.lane_cache[address]
    if (saved != code or not ins or ins.mnemonic != name or ins.size != length
            or ins.addr_size != 8):
        return None
    return ins


def execute(uc, address, size, side):
    ins = decode(side, address)
    if ins is not None:
        if "ymm" not in ins.op_str and ins.mnemonic not in CLEAR and ins.mnemonic not in BOTH_WIDTHS:
            # Leave the low-lane operation to the existing VEX.128 backend.
            from capstone import CS_AC_WRITE
            if ins.operands[0].access & CS_AC_WRITE:
                idx = register(ins, ins.operands[0], 16)
                if idx is not None:
                    uc.reg_write(side.YMM[idx], uc.reg_read(side.XMM[idx]))
            return
        if apply(side, ins):
            if side.cov is not None:
                side.cov.add((address, ins.size))
            return
    if side.ctx.end is None:
        side.ctx.end = ("unemulated", side.wide[address][1])
    uc.emu_stop()


def register(ins, op, width):
    from capstone.x86_const import X86_OP_REG
    if op.type == X86_OP_REG and op.size == width:
        name = ins.reg_name(op.reg)
        if name.startswith("ymm" if width == 32 else "xmm") and int(name[3:]) < 16:
            return int(name[3:])
    return None


def memory(side, ins, op, width, store):
    from capstone.x86_const import X86_OP_MEM, X86_REG_RIP
    from .emu import PAGE
    if op.type != X86_OP_MEM or op.size != width or op.mem.segment:
        return None
    address = op.mem.disp
    for reg, scale in ((op.mem.base, 1), (op.mem.index, op.mem.scale)):
        if not reg:
            continue
        if reg == X86_REG_RIP:
            address += ins.address + ins.size
        else:
            name = ins.reg_name(reg)
            if name not in side.R:
                return None
            address += side.uc.reg_read(side.R[name]) * scale
    address &= MASK
    if address + width > MASK + 1:
        return None
    if ins.mnemonic in ALIGNED and address % width:
        side.ctx.end = ("trap", 13)
        return None
    # Visit both pages of a straddling operand independently. Never record
    # a partial store if the second page cannot be mapped.
    access = side.U.UC_MEM_WRITE_UNMAPPED if store else side.U.UC_MEM_READ_UNMAPPED
    for pos in (address, address + width - 1):
        if not side.ensure(pos, 1) and not side._unmapped(side.uc, access, pos, 1, 0, None):
            return None
        if (address & -PAGE) == ((address + width - 1) & -PAGE):
            break
    return address


def apply(side, ins):
    from capstone.x86_const import X86_OP_IMM
    uc, ops, name = side.uc, ins.operands, ins.mnemonic

    def read(op, width=32):
        idx = register(ins, op, width)
        if idx is not None:
            return uc.reg_read((side.YMM if width == 32 else side.XMM)[idx])
        address = memory(side, ins, op, width, False)
        if address is not None:
            data = side.read(address, width)
            if data is not None:
                return int.from_bytes(data, "little")
        return None

    def write(op, value, width=32):
        idx = register(ins, op, width)
        if idx is not None:
            uc.reg_write(side.YMM[idx], value)
            return True
        address = memory(side, ins, op, width, True)
        return address is not None and side.write(address, value.to_bytes(width, "little"))

    if name in CLEAR:
        for i, reg in enumerate(side.YMM):
            uc.reg_write(reg, 0 if name == "vzeroall" else uc.reg_read(side.XMM[i]))
    elif name in BROADCAST and len(ops) == 2:
        width, lane = ops[0].size, BROADCAST[name]
        if width not in (16, 32) or register(ins, ops[0], width) is None:
            return False
        src = register(ins, ops[1], 16)
        if src is None:
            value = read(ops[1], lane)
            if value is None:
                return False
        elif lane < 16:
            value = uc.reg_read(side.XMM[src]) & ((1 << (lane * 8)) - 1)
        else:
            return False
        repeated = value.to_bytes(lane, "little") * (width // lane)
        if not write(ops[0], int.from_bytes(repeated, "little"), width):
            return False
    elif name == "vpalignr" and len(ops) == 4 and ops[3].type == X86_OP_IMM:
        width = ops[0].size
        if width not in (16, 32):
            return False
        # Concatenate and shift each 128-bit lane independently. Even a
        # count >= 32 reads the memory operand before producing zero.
        upper, lower = read(ops[1], width), read(ops[2], width)
        if upper is None or lower is None:
            return False
        shift = 8 * (ops[3].imm & 0xff)
        result = 0
        for offset in range(0, width * 8, 128):
            pair = (((upper >> offset) & LOW) << 128) | ((lower >> offset) & LOW)
            result |= ((pair >> shift) & LOW) << offset
        if not write(ops[0], result, width):
            return False
    elif name in CONSTANT_COMPARE and len(ops) == 3:
        # TRUE_UQ and FALSE_OQ produce a constant mask. Both still read
        # their inputs, and a signaling NaN raises invalid operation.
        width = ops[0].size
        if width not in (16, 32):
            return False
        a, b = read(ops[1], width), read(ops[2], width)
        if a is None or b is None:
            return False
        signaling = any(0x7f800000 < ((v >> shift) & 0x7fffffff) < 0x7fc00000
                        for v in (a, b) for shift in range(0, width * 8, 32))
        if signaling:
            csr = uc.reg_read(side.X.UC_X86_REG_MXCSR)
            if not csr & 0x80:
                return False
            uc.reg_write(side.X.UC_X86_REG_MXCSR, csr | 1)
        result = (1 << (width * 8)) - 1 if name == "vcmptrueps" else 0
        if not write(ops[0], result, width):
            return False
    elif name in TEST and len(ops) == 2:
        width, lane = ops[0].size, TEST[name]
        if width not in (16, 32):
            return False
        a, b = read(ops[0], width), read(ops[1], width)
        if a is None or b is None:
            return False
        # Floating tests inspect only the sign bit in each lane. VPTEST
        # uses every bit. Both define ZF and CF, and clear OF/SF/AF/PF.
        mask = ((1 << (width * 8)) - 1) // ((1 << lane) - 1) << (lane - 1)
        flags = uc.reg_read(side.X.UC_X86_REG_EFLAGS) & ~0x8d5
        flags |= 0 if a & b & mask else 0x40
        flags |= 0 if ~a & b & mask else 1
        uc.reg_write(side.X.UC_X86_REG_EFLAGS, flags)
    elif name in BLEND and len(ops) == 4:
        width, lane = ops[0].size, BLEND[name]
        if width not in (16, 32):
            return False
        a, b, select = (read(op, width) for op in ops[1:])
        if a is None or b is None or select is None:
            return False
        mask = sum(((1 << lane) - 1) << i for i in range(0, width*8, lane)
                   if select & (1 << (i + lane - 1)))
        if not write(ops[0], (a & ~mask) | (b & mask), width):
            return False
    elif name in MOVES and len(ops) == 2:
        value = read(ops[1])
        if value is None or not write(ops[0], value):
            return False
    elif name in BINARY and len(ops) == 3:
        a, b = read(ops[1]), read(ops[2])
        if a is None or b is None or not write(ops[0], BINARY[name](a, b)):
            return False
    elif name in PERMUTE_HALVES and len(ops) == 4 and ops[3].type == X86_OP_IMM:
        if register(ins, ops[0], 32) is None or register(ins, ops[1], 32) is None:
            return False
        # Both inputs are read before any write, even if both lanes zero.
        a, b = read(ops[1]), read(ops[2])
        if a is None or b is None:
            return False
        lanes = (a & LOW, a >> 128, b & LOW, b >> 128)
        control = ops[3].imm
        lo = 0 if control & 8 else lanes[control & 3]
        hi = 0 if control & 128 else lanes[(control >> 4) & 3]
        if not write(ops[0], lo | (hi << 128)):
            return False
    elif name in INSERT and len(ops) == 4 and ops[3].type == X86_OP_IMM:
        a, b = read(ops[1]), read(ops[2], 16)
        shift = (ops[3].imm & 1) * 128
        if a is None or b is None or not write(ops[0], (a & ~(LOW << shift)) | (b << shift)):
            return False
    elif name in EXTRACT and len(ops) == 3 and ops[2].type == X86_OP_IMM:
        a = read(ops[1])
        shift = (ops[2].imm & 1) * 128
        if a is None or not write(ops[0], (a >> shift) & LOW, 16):
            return False
    else:
        return False
    uc.reg_write(side.R["rip"], ins.address + ins.size)
    return True
