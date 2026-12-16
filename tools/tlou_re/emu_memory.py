"""Independent check of final bytes against the emulator's memory write hooks."""
import struct

from . import emu


def unobserved(base, before, after, written):
    """Count changed bytes with no recorded write. Avoid visiting equal spans."""
    if len(before) != len(after):
        raise ValueError("incomplete memory readback")
    if before == after:
        return 0
    count = 0
    for offset in range(0, len(before), 256):
        a, b = before[offset:offset+256], after[offset:offset+256]
        if a != b:
            count += sum(x != y and base + offset + i not in written
                         for i, (x, y) in enumerate(zip(a, b)))
    return count


def initial_pages(side, env, globs):
    """Reconstruct overlapping randomized globals in initialization order."""
    changed = {}
    if env.globals_mode:
        for g in globs:
            address = emu.BASE + g
            offset = (g * 7 + env.seed * 64) % (emu.SCR_SIZE - 256)
            for p in range(emu._pagedown(address), address + 256, emu.PAGE):
                if p not in side.mapped:
                    raise ValueError("randomized global page is missing")
                if p not in changed:
                    changed[p] = bytearray(side.image.page(p - emu.BASE))
                start = max(address, p)
                end = min(address + 256, p + emu.PAGE)
                changed[p][start-p:end-p] = env.scratch[offset+start-address:offset+end-address]
    for p in side.mapped:
        yield p, changed[p] if p in changed else side.image.page(p - emu.BASE)


def missed_changes(side, env, globs, written):
    """Check observable data regions, excluding private frames and stub arenas."""
    def count(address, initial):
        data = side.uc.mem_read(address, len(initial))
        return unobserved(address, initial, data, written)

    total = count(emu.SCR_BASE, env.scratch)
    total += count(emu.SCR_BASE + emu.SCR_SIZE, bytes(emu.PAGE))
    frame = struct.pack("<Q", emu.SENTINEL) + b"".join(struct.pack("<Q", q) for q in env.stack_args)
    total += count(emu.ENTRY_RSP, frame.ljust(emu.STACK_BASE + emu.STACK_SIZE - emu.ENTRY_RSP, b"\0"))
    for page, data in initial_pages(side, env, globs):
        total += count(page, data)
    if side.obj is not None:
        total += count(emu.OBJ_BASE, bytes(side.obj.blob).ljust(side.obj_pages, b"\0"))
    for page in side.auto:
        index = (page * 0x9E3779B97F4A7C15 >> 40) % (emu.SCR_SIZE // emu.PAGE)
        total += count(page, env.scratch[index * emu.PAGE:(index + 1) * emu.PAGE])
    return total
