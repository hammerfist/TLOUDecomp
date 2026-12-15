"""Synthetic section graphs and an actual isolated ELF link. No reference image."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
from types import SimpleNamespace as Record
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import build, data_layout, dependency_graph as graph, link_audit, objdiff


class Components(unittest.TestCase):
    def test_graph(self):
        sections = [Record(index=i, flags=f, size=1, type=1) for i, f in
                    enumerate([0, 6, 6, 2, 6, 6, 0, 0, 0])]
        sections[7].type = objdiff.SHT_SYMTAB
        sections[8] = Record(index=8, flags=0, type=18, link=7, data=struct.pack("<II", 0, 3))
        syms = [Record(index=i, shndx=n, name=name) for i, (n, name) in
                enumerate([(1, "caller"), (65535, "object"), (0, "a"), (0, "b"),
                           (2, "callee"), (0xfff1, "absolute")])]
        edges = {1: [1, 5], 2: [0, 3], 3: [0, 2], 4: [2, 2], 6: [3]}
        obj = Record(sections=sections, symbols=syms,
                     relocs={k: [Record(sym=i) for i in v] for k, v in edges.items()})
        masks, priorities, counts = graph.reachability(obj, {"b", "a"})
        self.assertEqual(masks[1:7], [1, 3, 1, 1, 0, 0])
        self.assertEqual(priorities, [("a", 2, 2), ("b", 1, 0)])
        self.assertEqual(counts, {0: 1, 1: 2, 3: 1})
        sections[8].data = b""
        with self.assertRaisesRegex(ValueError, "extended section"):
            graph.reachability(obj, {"a"})
        syms[1].shndx = 30
        with self.assertRaisesRegex(ValueError, "invalid section"):
            graph.reachability(obj, {"a"})

    def test_link(self):
        ld = build.find_tool("ld.lld")
        if not (ld and build.find_tool("llvm-objcopy") and build.find_tool("clang++")):
            self.skipTest("requires clang++, llvm-objcopy and ld.lld")
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            obj = out / "input.o"
            data_layout.assemble("""
.section .text.ok,"ax"
.globl ok
.type ok,@function
ok: ret
.size ok,.-ok
.section .text.bad,"ax"
.globl bad
.type bad,@function
bad: call missing
ret
.size bad,.-bad
.section .init_array,"aw",@init_array
.quad bad
""", obj)
            original = obj.read_bytes()

            def link(key, args):
                p = subprocess.run([ld, *args], cwd=out, capture_output=True)
                return p.returncode, p.stderr

            graph.check(out, link, obj.name, {"missing"}, link_audit.code_symbols)
            roots = (out / "component-roots.csv").read_text().splitlines()
            self.assertEqual([r.split(",")[0] for r in roots], ["symbol", "ok"])
            with self.assertRaisesRegex(ValueError, "link failed"):
                graph.strict_link(out, link, obj.name, {"bad"})
            with self.assertRaisesRegex(ValueError, "lost requested"):
                graph.strict_link(out, link, obj.name, {"ok", "absent"})
            self.assertEqual(obj.read_bytes(), original)


if __name__ == "__main__":
    unittest.main()
