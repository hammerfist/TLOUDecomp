"""Synthetic identity and ambiguity checks for the differential harness."""
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace as Record
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import emu


TABLE = bytes(16) + (emu.BASE + 8000).to_bytes(8, "little")


class EmulationSymbols(unittest.TestCase):
    def test_argument_registers(self):
        h = object.__new__(emu.Harness)
        h._sigs = {}
        h.image = Record(bool_returns=set())
        signature = "Unk_Vec4 f(const Unk_Vec4 &a, const Unk_Vec4 &b, bool keep)"
        h.con = Record(execute=lambda *args: Record(fetchone=lambda: (signature,)))
        self.assertEqual(h.arg_counts(0xc6e230), ((64, 64, 64, 8), ()))
        self.assertEqual(h.arg_counts(0xc6e231), ((64, 64, 8), ()))
        signature = ""
        ev = Record(variadic_callee=False, int_lb=0, sse_lb=1)
        h.abi = Record(analyze=lambda *args: ev)
        h.names = Record(funcs={k: "func" for k in (0x786e20, 0x786e21)})
        self.assertEqual(h.arg_counts(0x786e20), ((), (32,)))
        self.assertEqual(h.arg_counts(0x786e21), ((), (64,)))

    def test_numeric_array_pointers_keep_their_offsets(self):
        image = Record(vptrs={}, in_image=lambda v: True, is_rodata=lambda v: True)
        # All three buffers and every interior pointer would be the same
        # empty string if comparison stopped at the first zero byte.
        side = Record(image=image, obj=None, read=lambda a, n: bytes(n))
        pointers = set()
        for offset, size in ((0x10a31b8, 8), (0x10a3380, 52), (0x10a2ac0, 20)):
            base = emu.BASE + offset
            for pointer in range(base, base + size):
                result = emu.Side.canon(side, pointer)
                self.assertEqual(result, pointer)
                self.assertNotIn(result, pointers)
                pointers.add(result)
            self.assertEqual(emu.Side.canon(side, base + size), ("str", b""))

    def test_literal_page_tail(self):
        image = Record(vptrs={}, in_image=lambda v: True, is_rodata=lambda v: True)
        address = emu.BASE + emu.PAGE - 3
        side = Record(image=image, obj=None, read=lambda a, n: b"ok\x00" if n == 3 else None)
        self.assertEqual(emu.Side.canon(side, address), ("str", b"ok"))
        side.read = lambda a, n: b"abc" if a == address else b"de\x00" + bytes(n-3)
        self.assertEqual(emu.Side.canon(side, address), ("str", b"abcde"))
        side.read = lambda a, n: b"abc" if a == address else None
        self.assertEqual(emu.Side.canon(side, address), address)

    def test_virtual_counter(self):
        try:
            import unicorn
        except ImportError:
            self.skipTest("requires Unicorn")
        # Save both zero-extended halves across two counter reads.
        code = bytes.fromhex("0f31 4889c1 4889d6 0f31 90")
        start = emu.SCR_BASE
        end = start + len(code) - 1
        image = Record(in_image=lambda a: False)
        side = emu.Side(image, start, end+1, end+1, None, True,
                        counters=[(start, 2), (start+8, 2)])
        side.uc.mem_write(start, code)
        for seed in (1, 0, 1):
            side.ctx = emu.RunCtx(Record(seed=seed), None)
            side.uc.emu_start(start, end, count=10)
            r = lambda name: side.uc.reg_read(side.R[name])
            first = (r("rsi") << 32) | r("rcx")
            second = (r("rdx") << 32) | r("rax")
            self.assertEqual(second - first, 17 + seed)
            self.assertEqual(r("rdx"), 3 if seed else 1)
            self.assertEqual(side.ctx.calls, [("rdtsc", 0), ("rdtsc", 1)])
            side.uc.emu_start(start + 8, end, count=2)
            third = (r("rdx") << 32) | r("rax")
            self.assertGreater(third, second)
            self.assertNotEqual(third - second, second - first)
            self.assertEqual(side.ctx.calls[-1], ("rdtsc", 2))
            self.assertEqual(side.ctx.ncalls, 0)
            self.assertIsNone(side.ctx.end)

    def test_explicit_constructor_calls(self):
        symbol = "_ZN10BoundFrameC1ERKS_"
        base = "_ZN10BoundFrameC2ERKS_"
        target = 0x900000
        markers = {base: {("file", target)}}
        elf = Record(read=lambda pc, n: b"\xe8" + (target-pc-5).to_bytes(4, "little"))
        self.assertEqual(emu.complete_constructors(markers, elf), {symbol: target})
        markers[base].add(("file", target+1))
        self.assertFalse(emu.complete_constructors(markers, elf))
        markers[base] = {("file", target+1)}
        self.assertFalse(emu.complete_constructors(markers, elf))
        markers[base] = {("file", target)}
        elf.read = lambda pc, n: b"\x90" + (target-pc-5).to_bytes(4, "little")
        self.assertFalse(emu.complete_constructors(markers, elf))

    def test_empty_state_slot(self):
        def word(n):
            return n.to_bytes(8, "little")
        base = bytes(16) + b"".join(word(emu.BASE + x) for x in
                                   (0xa7d4a0, 0xa7d4b0, 0xa7d4c0, 1, 2, 3, 0xa7d4d0))
        image = Record(vptrs={emu.BASE+0x14edf80: base}, elf=Record(read=lambda a, n: b"\xc3"))
        proc = Record(shndx=2, name="_ZN19Unk_ProcessStateObj4ExitEv", type=2, size=1, value=0)
        table = Record(shndx=1, name="_ZTV4Test", type=1, size=72, value=0)
        obj = Record(symbols=[proc, table], sections=[None, Record(flags=2, size=72)])
        local = emu.OBJ_BASE + 72
        sec = {1: emu.OBJ_BASE, 2: local}
        blob = base[:48] + word(local) + base[56:] + b"\xc3"
        slots = emu.process_state_slots(obj, sec, blob, image)
        self.assertEqual(slots, {(4, local): emu.BASE+2})
        aliases = emu.table_aliases(obj, sec, blob, {base: emu.BASE+0x14edf80}, slots)
        self.assertEqual(aliases[emu.OBJ_BASE+16][1], blob[:72])
        self.assertFalse(emu.table_aliases(obj, sec, blob, {base: None}, slots))
        self.assertFalse(emu.table_aliases(obj, sec, blob, {base: 100}, {(3, local): emu.BASE+2}))
        self.assertFalse(emu.process_state_slots(obj, sec, blob[:-1]+b"\x90", image))
        proc.name = "other"
        self.assertFalse(emu.process_state_slots(obj, sec, blob, image))

    def test_integer_stub_widths(self):
        value = 0xfe00000002
        self.assertEqual(emu.stub_integer_result(value, 0x278fe0, set()), 0xfe00000001)
        self.assertEqual(emu.stub_integer_result(value, 0x817b80, set()), 2)
        self.assertEqual(emu.stub_integer_result(value, 0x817b81, set()), value)
        self.assertEqual(emu.stub_integer_result(value, 100, {100}), 0xfe00000001)

    def test_return_registers(self):
        for type_name, bits in (("Unk_Vec2", 64), ("Unk_HudVec2", 64), ("Unk_Vec3f", 96)):
            plan = emu.make_plan(type_name + " f()", "", None, "f")
            self.assertEqual(plan.ret, ("sse", bits))
        plan = emu.make_plan("__attribute__((always_inline)) float f()", "", None, "f")
        self.assertEqual(plan.ret, ("sse", 32))
        read = {1: (1 << 64) + 71, 2: (1 << 40) + 12}.__getitem__
        self.assertEqual(emu.sse_result(read, [1], 64), 71)
        self.assertEqual(emu.sse_result(read, [1, 2], 96), (12 << 64) + 71)

    def test_constant_identity(self):
        from tlou_re import emu_data, objdiff
        addr = 0x200000
        buf = bytes((0, 0, 4, 0))
        section = Record(type=1, flags=2, size=16, data=buf + bytes(12))
        symbol = Record(type=objdiff.STT_OBJECT, name="table", index=2, bind=0,
                        size=4, value=0, shndx=1)
        obj = Record(sections=[None, section], symbols=[symbol], relocs={1: [Record(offset=4)]})
        image = Record(ro=[(addr, addr+4)], elf=Record(read=lambda pc, n: buf))
        with patch.dict(emu_data.REFERENCES, {"file": {"table": (addr, 4, 120, 0)}}), \
                patch.object(emu_data, "target", return_value=addr) as target:
            self.assertEqual(emu_data.aliases(obj, image, "file"), {2: addr})
            section.data = bytes(16)
            self.assertFalse(emu_data.aliases(obj, image, "file"))
            section.data = buf + bytes(12)
            obj.relocs[1][0].offset = 3
            self.assertFalse(emu_data.aliases(obj, image, "file"))
            obj.relocs[1].clear()
            target.return_value = addr + 1
            self.assertFalse(emu_data.aliases(obj, image, "file"))

    def test_explicit_alias(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "aliases.h"
            path.write_text('void sub_0123456(T*) __asm__("_Z5aliasv");\n'
                            '// void sub_0123456(T*) __asm__("ignored");\n'
                            'void sub_0123457(T*) __asm__("first");\n'
                            'void sub_0123457(T*) __asm__("second");\n')
            aliases = {}
            emu.declared_bool_results(root, aliases)
            self.assertEqual(aliases[0x123456], {("sub_0123456", "_Z5aliasv")})
            self.assertEqual(len(aliases[0x123457]), 2)

    def test_alias_does_not_replace_constructor(self):
        def plan(text):
            return emu.make_plan(text, "", None, "Widget::Widget", "sub_0123456")

        ctor = plan("Widget::Widget()")
        self.assertEqual(ctor.ret, ("void",))
        self.assertEqual(ctor.int_kinds[0], ("ptr", False))
        free = plan("void sub_0123456(Widget* target)")
        self.assertEqual(free.ret, ("void",))
        self.assertTrue(free.proto_text)
        self.assertFalse(plan("void unrelated(Widget*)").proto_text)

    def test_constructor_name(self):
        text = "__attribute__((constructor)) void example()"
        self.assertEqual(emu.make_plan(text, "", None, "example").ret, ("void",))
        self.assertFalse(emu.make_plan(text, "", None, "other").proto_text)
        text = "static void __attribute__((constructor, used)) example()"
        self.assertEqual(emu.make_plan(text, "", None, "example").ret, ("void",))
        self.assertFalse(emu.make_plan(text, "", None, "other").proto_text)

    def test_handle_output(self):
        memory = bytearray(range(32))

        def write(addr, data):
            memory[addr:addr+len(data)] = data
            return True

        side = Record(write=write, read=lambda a, n: memory[a:a+n])
        self.assertTrue(emu.handle_output(side, 0, 0))
        self.assertEqual(memory[:4], b"\xff" * 4)
        self.assertTrue(emu.handle_output(side, 4, 4))
        self.assertEqual(memory[4:8], bytes(range(16, 20)))
        self.assertTrue(emu.handle_output(side, 16, 4))
        self.assertEqual(memory[16:20], b"\xff" * 4)
        self.assertFalse(emu.handle_output(side, 4, 18))
        side.write = lambda *_: False
        self.assertFalse(emu.handle_output(side, 4, 0))

    def test_body_handle_output(self):
        reads = {0x1050: bytes(8), emu.BASE + 0x1513018: (4096).to_bytes(8, "little")}
        writes = {}
        side = Record(read=lambda a, n: reads.get(a),
                      write=lambda a, data: writes.setdefault(a, data) == data)
        for addr in (0, 0x1000):
            self.assertTrue(emu.body_handle_output(side, 1, addr))
            self.assertEqual(writes[1], bytes(12))
        reads[0x1050] = bytes([5, 0, 0, 0, 3, 0, 12, 4])
        self.assertTrue(emu.body_handle_output(side, 2, 0x1000))
        self.assertEqual(writes[2], (4120).to_bytes(8, "little") + (5).to_bytes(4, "little"))
        reads[0x1050] = bytes([5, 0, 0, 0, 0, 32, 0, 0])
        self.assertFalse(emu.body_handle_output(side, 3, 0x1000))
        self.assertFalse(emu.body_handle_output(side, 3, 0x2000))
        self.assertNotIn(3, writes)

    def test_erase_result(self):
        self.assertEqual(emu.bool_result(0x123400, 0x158b0), 0)
        self.assertEqual(emu.bool_result(0x123408, 0x158b0), 1)
        self.assertEqual(emu.bool_result(0x123408, 0x158c0), 0x123401)

    def test_self_link_and_verified_table(self):
        from tlou_re import objdiff
        sym = Record(value=8, size=24, shndx=2)
        rels = [Record(type=objdiff.R_64, offset=x) for x in (8, 16)]
        obj = Record(relocs={2: rels})
        slot = emu.OBJ_BASE + 0x110
        address = 0x1501000
        base = emu.OBJ_BASE + 8
        data = bytearray(b"".join(v.to_bytes(8, "little") for v in (0, base+16, slot, 7)))
        tables = {slot: (emu.BASE + 8000, TABLE)}
        layout = ({2: emu.OBJ_BASE}, data, tables)
        result = emu.relocated_initializer(obj, sym, address, layout)
        self.assertEqual(result, b"".join(v.to_bytes(8, "little") for v in (
            emu.BASE + address + 16, emu.BASE + 8000, 7)))
        self.assertEqual(int.from_bytes(data[8:16], "little"), base + 16)
        self.assertIsNone(emu.relocated_initializer(obj, sym, address, None))
        tables.clear()
        self.assertIsNone(emu.relocated_initializer(obj, sym, address, layout))

    def test_invalid_initializer_link(self):
        from tlou_re import objdiff
        sym = Record(value=0, size=16, shndx=1)
        link = Record(type=objdiff.R_64, offset=0)
        obj = Record(relocs={1: [link]})
        data = bytearray(16)
        layout = ({1: emu.OBJ_BASE}, data, {})
        for ptr in (emu.OBJ_BASE - 1, emu.OBJ_BASE + 16, 0):
            data[:8] = ptr.to_bytes(8, "little")
            self.assertIsNone(emu.relocated_initializer(obj, sym, 32, layout))
        data[:8] = emu.OBJ_BASE.to_bytes(8, "little")
        for kind, off in ((objdiff.R_PC32, 0), (objdiff.R_64, -8), (objdiff.R_64, 1),
                          (objdiff.R_64, 16)):
            link.type, link.offset = kind, off
            self.assertIsNone(emu.relocated_initializer(obj, sym, 32, layout))
        link.type, link.offset = objdiff.R_64, 0
        obj.relocs[1].append(link)
        self.assertIsNone(emu.relocated_initializer(obj, sym, 32, layout))

    def test_linked_object_requires_complete_match(self):
        from tlou_re import build, data_layout, objdiff
        if not build.find_tool("clang++"):
            self.skipTest("requires clang++")
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "probe.o"
            data_layout.assemble("""
.data
.local anchor
.type anchor,@object
anchor: .quad anchor+8, 9
.size anchor,16
.text
leaq anchor(%rip),%rax
ret
""", path)
            obj = objdiff.ElfObject.load(str(path))
            text = next(s.index for s in obj.sections if s.name == ".text")
            sym = next(s for s in obj.symbols if s.name == "anchor")
            addr = 0x1501000
            blob = bytearray((emu.OBJ_BASE+8).to_bytes(8, "little") + (9).to_bytes(8, "little"))
            page = bytearray(emu.PAGE)
            page[:16] = (emu.BASE+addr+8).to_bytes(8, "little") + blob[8:]
            image = Record(writable=[(addr, addr+16)], page=lambda p: bytes(page))
            layout = ({sym.shndx: emu.OBJ_BASE}, blob, {})
            refs = {sym.index: addr}
            self.assertFalse(emu.local_data_targets(obj, text, image, {}, layout))
            self.assertFalse(emu.local_data_targets(obj, text, image, refs))
            self.assertEqual(emu.local_data_targets(obj, text, image, refs, layout), {3: addr})
            page[15] ^= 1
            self.assertFalse(emu.local_data_targets(obj, text, image, refs, layout))

    def test_bool_registers(self):
        plan = emu.make_plan("void sample(bool a, unsigned char b, bool* c)", "", None)
        control = emu.make_plan("void sample(unsigned char a, unsigned char b, bool* c)", "", None)
        self.assertEqual(plan.int_kinds[:3], [("bool",), ("int", 8, False), ("ptr", True)])
        seen = set()
        for seed in range(8):
            test = emu.Env(seed, plan)
            other = emu.Env(seed, control)
            seen.add(test.int_args[0] & 0xFFFFFFFF)
            self.assertEqual(test.int_args[0], other.int_args[0] & ~0xFE)
            self.assertEqual(test.int_args[1:], other.int_args[1:])
            self.assertEqual(test.sse_args, other.sse_args)
        self.assertEqual(seen, {0, 1})

    def test_scratch_cache_replays_rng(self):
        import random
        plan = emu.make_plan("int sample(int a, float b)", "", None)
        for seed in (0, 1, 2, 3, 7, 65):
            rng = random.Random(0x5EED0000 + seed)
            raw = emu.Env._scratch(rng, seed)
            first = emu.Env(seed, plan)
            second = emu.Env(seed, plan)
            self.assertIsInstance(first.scratch, bytes)
            self.assertEqual(raw, first.scratch)
            self.assertIs(first.scratch, second.scratch)
            self.assertEqual(emu.Env._seed_data(seed)[1], rng.getstate())
            self.assertEqual(first.int_args, second.int_args)
            self.assertEqual(first.stub_value(2), second.stub_value(2))

    def test_startup_entry(self):
        image = Record(ctors={10})
        fun = Record(name="_GLOBAL__sub_I_a.cpp", shndx=3, value=16)
        section = Record(name=".ctors", index=2, size=8)
        rel = Record(offset=0, sym=0, addend=16, type=1)
        obj = Record(sections=[section], symbols=[Record(shndx=3, value=0)], relocs={2: [rel]})
        self.assertTrue(emu.startup_entry(obj, fun, image, 10))
        section.name = ".init_array"
        self.assertTrue(emu.startup_entry(obj, fun, image, 10))
        self.assertFalse(emu.startup_entry(obj, fun, image, 11))
        for item, field, value in ((rel, "offset", 8), (rel, "type", 2), (rel, "addend", 12),
                                   (section, "name", ".data"), (fun, "name", "ordinary"),
                                   (fun, "shndx", 4)):
            old = getattr(item, field)
            setattr(item, field, value)
            self.assertFalse(emu.startup_entry(obj, fun, image, 10))
            setattr(item, field, old)

    def test_boolean_callees(self):
        with tempfile.TemporaryDirectory() as root:
            Path(root, "first.h").write_text("""
bool sub_0100000(int);
bool sub_0100001(void);
bool* sub_0100002(int);
// bool sub_0100003(void);
/* bool sub_0100004(void); */
inline bool wrapper() { return sub_0100001(); }
""")
            Path(root, "second.h").write_text("int sub_0100000(int);")
            self.assertEqual(emu.declared_bool_results(root), {0x100001})
        for i in range(256):
            self.assertEqual(emu.bool_result(0x123400 | i), 0x123400 | int(i != 0))

    def test_primary(self):
        with tempfile.TemporaryDirectory() as root, patch.object(emu.dbm, "ROOT", root):
            path = Path(root) / "db/curated/vtables.csv"
            path.parent.mkdir(parents=True)
            data = bytearray(3*emu.PAGE)
            start = emu.PAGE - 8
            data[start:start+24] = TABLE
            image = Record(ro=[(0, len(data))], page=lambda p: bytes(data[p:p+emu.PAGE]))
            rows = f"addr,n_slots,region\n{start:x},1,relro\n40,1,data\n"
            path.write_bytes(rows.encode())
            target = emu.BASE + start + 16
            matches, pointers = emu.table_identities(image)
            self.assertEqual(matches, {TABLE: target})
            self.assertEqual(pointers, {target: TABLE})
            data[32:56] = TABLE
            path.write_bytes((rows + "20,1,relro\n").encode())
            self.assertIsNone(emu.table_identities(image)[0][TABLE])
            data[32] = 1
            self.assertEqual(emu.table_identities(image)[0], matches)
            image.ro = [(start+1, len(data))]
            self.assertFalse(emu.table_identities(image)[0])

    def test_alias(self):
        def symbol(offset):
            return Record(shndx=1, name="_ZTV1T", value=offset, type=1, size=24)

        obj = Record(sections=[None, Record(flags=2, size=48)], symbols=[symbol(0)])
        entries = {TABLE: emu.BASE + 64}
        addr = {1: emu.OBJ_BASE}
        ptr = emu.OBJ_BASE + 16
        aliases = emu.table_aliases(obj, addr, TABLE, entries)
        self.assertEqual(aliases, {ptr: (emu.BASE+64, TABLE)})
        self.assertFalse(emu.table_aliases(obj, addr, TABLE[:-1], entries))
        self.assertFalse(emu.table_aliases(obj, addr, bytes(24), entries))
        obj.symbols.append(symbol(24))
        self.assertFalse(emu.table_aliases(obj, addr, TABLE*2, entries))
        side = Record(image=Record(vptrs={emu.BASE+64: TABLE}, in_image=lambda v: False),
                      obj=Record(vptrs=aliases, blob=TABLE, strings=[]), read=lambda a, n: TABLE)
        self.assertEqual(emu.Side.canon(side, ptr), emu.Side.canon(side, emu.BASE+64))
        side.read = lambda a, n: bytes(24)
        self.assertNotEqual(emu.Side.canon(side, ptr), emu.Side.canon(side, emu.BASE+64))

    def test_bss_displacement(self):
        from tlou_re import build, data_layout, objdiff
        if not build.find_tool("clang++"):
            self.skipTest("requires clang++")
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "probe.o"
            data_layout.assemble("""
.bss
.zero 32
.local _ZL9g_1600100
.type _ZL9g_1600100,@object
_ZL9g_1600100: .zero 8
.size _ZL9g_1600100,8
.text
movl _ZL9g_1600100(%rip),%eax
movl $1,_ZL9g_1600100+4(%rip)
movq _ZL9g_1600100+4(%rip),%rax
leaq _ZL9g_1600100+4(%rip),%rax
ret
""", path)
            obj = objdiff.ElfObject.load(str(path))
            text = next(s.index for s in obj.sections if s.name == ".text")
            image = Record(writable=[(0x1600100, 0x1600108)])
            expected = 0x1600100-32
            self.assertEqual(emu.local_data_targets(obj, text, image), {2: expected, 8: expected, 26: expected})
            image.writable = []
            self.assertFalse(emu.local_data_targets(obj, text, image))

    def test_initialized_displacement(self):
        from tlou_re import build, data_layout, objdiff
        if not build.find_tool("clang++"):
            self.skipTest("requires clang++")
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "initialized.o"
            data_layout.assemble("""
.data
.zero 32
.local _ZL9g_1520ffc
.type _ZL9g_1520ffc,@object
_ZL9g_1520ffc: .long 11,22
.size _ZL9g_1520ffc,8
.text
movl _ZL9g_1520ffc(%rip),%eax
movl $1,_ZL9g_1520ffc+4(%rip)
movq _ZL9g_1520ffc+4(%rip),%rax
ret
""", path)
            obj = objdiff.ElfObject.load(str(path))
            text = next(s.index for s in obj.sections if s.name == ".text")
            storage = next(s.index for s in obj.sections if s.name == ".data")
            addr = 0x1520ffc
            start = addr & -emu.PAGE
            data = bytearray(2*emu.PAGE)
            data[addr-start:addr-start+8] = (11 + (22 << 32)).to_bytes(8, "little")
            image = Record(writable=[(addr, addr+8)],
                           page=lambda p: bytes(data[p-start:p-start+emu.PAGE]))
            self.assertEqual(emu.local_data_targets(obj, text, image), {2: addr-32, 8: addr-32})
            # Even the read of the first word must remain local if the second differs.
            data[addr-start+7] ^= 1
            self.assertFalse(emu.local_data_targets(obj, text, image))
            data[addr-start+7] ^= 1
            obj.relocs[storage] = [Record(offset=32)]
            self.assertFalse(emu.local_data_targets(obj, text, image))
            obj.relocs[storage] = []
            image.writable = [(addr, addr+4)]
            self.assertFalse(emu.local_data_targets(obj, text, image))

    def test_destructor_pair(self):
        markers = {"_ZN1TD0Ev": {("file", 120)}, "_ZN1TD2Ev": {("file", 100)}}
        pair = bytes(16) + b"".join((emu.BASE+n).to_bytes(8, "little") for n in (100, 120))
        resolve = emu.complete_destructors
        self.assertEqual(resolve(markers, {10: pair}, {100, 120}), {"_ZN1TD1Ev": 100})
        self.assertFalse(resolve(markers, {10: pair, 20: pair}, {100, 120}))
        markers["_ZN1TD2Ev"] = {("file", 105)}
        self.assertFalse(resolve(markers, {10: pair}, {100, 105, 120}))

    def test_bindings(self):
        self.assertEqual(emu.reviewed_symbols({}), {})
        self.assertEqual(emu.reviewed_symbols({0xc81050}), {"_Z11sub_0c81050Pv": 0xc81050, "_ZdlPv": 0xc81050})
        names = object.__new__(emu.Names)
        names.by_sym, names.reviewed = {}, {"helper": 10}
        names.res = lambda raw: []
        names.res.names, names.by_name, names._dm = {}, {}, {"helper": "helper"}
        self.assertEqual(names.lookup("helper", True), 10)
        self.assertIsNone(names.lookup("helper", False))
        names.by_sym["helper"] = 20
        self.assertEqual(names.lookup("helper", True), 20)


if __name__ == "__main__":
    unittest.main()
