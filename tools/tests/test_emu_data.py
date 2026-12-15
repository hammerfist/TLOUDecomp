"""Named data bindings must have both source and instruction evidence."""
from pathlib import Path
import sys
from types import SimpleNamespace as Record
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import emu_data, objdiff


class DataAnchors(unittest.TestCase):
    def test_instruction(self):
        pc = 0x100
        # Synthetic MOV eax,[rip+4] and LEA rax,[rip+4].
        mov = bytes.fromhex("8b 05 04 00 00 00")
        lea = bytes.fromhex("48 8d 05 04 00 00 00")
        self.assertEqual(emu_data.target(pc, mov, 4, 8), pc + 6)
        self.assertEqual(emu_data.target(pc, lea, 0, 1), pc + 11)
        self.assertIsNone(emu_data.target(pc, mov, 4, 7))
        self.assertIsNone(emu_data.target(pc, mov, -1, 8))
        self.assertIsNone(emu_data.target(pc, b"\x90", 0, 8))
        self.assertIsNone(emu_data.target(pc, b"", 0, 8))

    def test_bind(self):
        addr = 0x1600100
        source = "src/example.cpp"
        refs = {source: {"count": (addr, 4, addr-10, 0)}}
        symbol = Record(size=4, type=objdiff.STT_OBJECT, bind=1, name="count",
                        index=2, value=0, shndx=1)
        section = Record(type=objdiff.SHT_NOBITS, flags=3, size=4)
        obj = Record(symbols=[symbol], sections=[None, section])
        elf = Record(read=lambda a, n: bytes.fromhex("8b 05 04 00 00 00"))
        image = Record(elf=elf, writable=[(addr, addr+4)])
        with patch.object(emu_data, "REFERENCES", refs):
            self.assertEqual(emu_data.aliases(obj, image, source), {2: addr})
            self.assertFalse(emu_data.aliases(obj, image, "src/other.cpp"))
            for item, field, wrong in ((symbol, "size", 8), (symbol, "bind", 2),
                                       (symbol, "shndx", 0), (symbol, "value", 1),
                                       (section, "type", 1), (section, "flags", 2),
                                       (image, "writable", [(addr, addr+3)])):
                old = getattr(item, field)
                setattr(item, field, wrong)
                self.assertFalse(emu_data.aliases(obj, image, source))
                setattr(item, field, old)
            elf.read = lambda a, n: bytes.fromhex("8b 05 08 00 00 00")
            self.assertFalse(emu_data.aliases(obj, image, source))


if __name__ == "__main__":
    unittest.main()
