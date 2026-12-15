"""Bit-exact VEX.128 lane operations missing from some Unicorn builds.

Called only on UC_ERR_INSN_INVALID. Decline all unsupported operand shapes.
The input and output integers preserve every bit, including NaN payloads.
"""


def permute(value, control, bits, immediate):
    mask = (1 << bits) - 1
    result = 0
    for i in range(128 // bits):
        if immediate:
            index = control >> (i * (2 if bits == 32 else 1))
        else:
            index = control >> (i * bits + (1 if bits == 64 else 0))
        index &= (128 // bits) - 1
        result |= ((value >> (index * bits)) & mask) << (i * bits)
    return result


def blend(a, b, control):
    mask = 0
    for bit in range(0, 128, 32):
        if control & (1 << (bit+31)):
            mask |= 0xffffffff << bit
    return (a & ~mask) | (b & mask)


def apply(side, ins):
    from capstone.x86_const import X86_OP_MEM, X86_OP_REG, X86_OP_IMM, X86_REG_RIP
    mnemonic = ins.mnemonic
    arity = {"vbroadcastss": 2, "vpermilps": 3, "vpermilpd": 3, "vblendvps": 4}
    if (mnemonic not in arity or ins.bytes[0] != 0xc4 or ins.bytes[2] & 4
            or ins.addr_size != 8 or len(ins.operands) != arity[mnemonic]):
        return False

    def vector(op):
        if op.type == X86_OP_REG and op.size == 16:
            name = ins.reg_name(op.reg)
            if name.startswith("xmm") and int(name[3:]) < 16:
                return int(name[3:])
        return None

    def read(op, count=16):
        index = vector(op)
        if index is not None:
            return side.uc.reg_read(side.XMM[index]) & ((1 << (count*8))-1)
        if op.type != X86_OP_MEM or op.size != count or op.mem.segment:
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
        data = side.read(address & ((1 << 64)-1), count)
        return int.from_bytes(data, "little") if data is not None else None

    ops = ins.operands
    dst = vector(ops[0])
    if dst is None:
        return False
    source = read(ops[1], 4 if mnemonic == "vbroadcastss" else 16)
    if source is None:
        return False
    if mnemonic == "vbroadcastss":
        result = source * 0x1000000010000000100000001
    elif mnemonic == "vblendvps":
        b, control = read(ops[2]), read(ops[3])
        if b is None or control is None:
            return False
        result = blend(source, b, control)
    else:
        immediate = ops[2].type == X86_OP_IMM
        control = ops[2].imm if immediate else read(ops[2])
        if control is None:
            return False
        result = permute(source, control, 32 if mnemonic == "vpermilps" else 64, immediate)
    # A VEX.128 destination clears the high half of the YMM register.
    side.uc.reg_write(getattr(side.X, f"UC_X86_REG_YMM{dst}"), result)
    side.uc.reg_write(side.R["rip"], ins.address + ins.size)
    return True
