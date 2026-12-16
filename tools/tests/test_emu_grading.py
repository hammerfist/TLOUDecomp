"""Synthetic verdict and state-isolation tests. No image, symbols or database."""
import unittest
from types import SimpleNamespace as NS
from unittest.mock import patch
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tlou_re import emu


class Grading(unittest.TestCase):
    def measure(self, cases, cutoff=None):
        try:
            import capstone
        except ImportError:
            self.skipTest("requires Capstone")
        h = object.__new__(emu.Harness)
        h.seeds = len(cases)
        h.image = h.names = None
        h.assert_funcs = set()
        h.abi = NS(analyze=lambda *args: None)
        h.screen = lambda *args: ([], [(0, 1), (1, 1)])
        h.globals_of = lambda *args: []
        loaded = NS(code=[], unresolved=[], entry=10, lo=10, hi=12, func_end=12)
        orig, reco = NS(cov=set()), NS(cov=None)

        def run(side, entry, seed, plan, globs):
            left, right, span = cases[seed]
            if side is orig:
                side.cov.add((emu.BASE, span))
            end = left if side is orig else right
            return emu.Outcome(end=(end,), timeout=end == "limit")

        h.run = run
        f = dict(addr=0, size=2, kind="func", signature="", source_file=None)
        result = emu.Result(0, "test", "")
        ticks = [0] + [10 if cutoff is not None and i >= cutoff else 0 for i in range(len(cases))]
        fake_time = NS(time=lambda: ticks.pop(0), monotonic=lambda: ticks.pop(0))
        with patch.multiple(emu, load_object=lambda *a: loaded, startup_entry=lambda *a: False,
                            Env=lambda seed, plan: seed, make_plan=lambda *a: NS(proto_text=""),
                            Side=lambda *args: orig if args[5] else reco, TIME_BUDGET=5, time=fake_time):
            return h._test(f, result, True, True)

    def test_limit_cannot_supply_missing_coverage(self):
        for ends in [("ret", "limit"), ("limit", "ret")]:
            result = self.measure([("ret", "ret", 1)] * 3 + [(*ends, 2)])
            self.assertEqual((result.verdict, result.coverage), ("agree-partial", 0.5))

    def test_cutoff_cannot_pass(self):
        r = self.measure([("ret", "ret", 2)] * 4, cutoff=3)
        self.assertEqual((r.verdict, r.budget), ("unsupported", 3))

    def test_fraction_rounds_up(self):
        r = self.measure([("ret", "ret", 2)] * 2 + [("limit", "limit", 1)])
        self.assertEqual(r.verdict, "unsupported")

    def test_return_count_requires_both_sides(self):
        r = self.measure([("ret", "fault", 2)])
        self.assertEqual((r.verdict, r.returned), ("fail", 0))

    def test_three_quarters_inclusive(self):
        r = self.measure([("ret", "ret", 2)] * 3 + [("limit", "limit", 1)])
        self.assertEqual((r.verdict, r.returned), ("pass", 3))

    def test_matching_faults_without_returns_are_partial(self):
        r = self.measure([("fault", "fault", 2)] * 4)
        self.assertEqual((r.verdict, r.conclusive, r.returned), ("agree-partial", 4, 0))

    def test_faults_preserve_existing_block_metric(self):
        r = self.measure([("ret", "ret", 1), ("fault", "fault", 2)])
        self.assertEqual((r.verdict, r.conclusive, r.returned), ("pass", 2, 1))

    def test_recording_requires_all_normal_trials(self):
        for cases, expected in [
            ([("ret", "ret", 2)] * 4, True),
            ([("ret", "ret", 1), ("fault", "fault", 2)], False),
            ([("ret", "ret", 2)] * 3 + [("limit", "limit", 1)], False),
            ([("ret", "ret", 1)] * 4, False),
            ([("ret", "fault", 2)], False),
        ]:
            with self.subTest(cases=cases):
                r = self.measure(cases)
                self.assertEqual(emu.fully_returned(r), expected)
        r = self.measure([("ret", "ret", 1), ("fault", "fault", 2)])
        self.assertEqual((r.attempted, r.normal_coverage, r.coverage), (2, 0.5, 1))
        self.assertEqual(self.measure([("ret", "fault", 2)]).first_difference, 0)

    def test_recording_minimum(self):
        for n in (1, 8, 63, 64, 65):
            r = self.measure([("ret", "ret", 2)] * n)
            self.assertTrue(emu.fully_returned(r))
            self.assertFalse(emu.eligible_for_record(r))
            r.memory_trials = n
            self.assertEqual(emu.eligible_for_record(r), n >= 64)
            r.missed_object = 1
            self.assertFalse(emu.eligible_for_record(r))
            r.missed_object, r.missed_reference = 0, 1
            self.assertFalse(emu.eligible_for_record(r))
            r.missed_reference = 0
            r.invalid_bool_object = 1
            self.assertFalse(emu.eligible_for_record(r))
            r.invalid_bool_reference, r.invalid_bool_object = 1, 0
            self.assertFalse(emu.eligible_for_record(r))
        self.assertFalse(emu.eligible_for_record(
            self.measure([("ret", "ret", 2)] * 63 + [("fault", "fault", 2)])))

    def test_reset_restores_flags_and_reserved_pages(self):
        try:
            import unicorn
        except ImportError:
            self.skipTest("requires Unicorn")
        side = emu.Side(NS(in_image=lambda p: False), emu.BASE, emu.BASE+2, emu.BASE+2, None, True)
        reg = side.X.UC_X86_REG_EFLAGS
        initial = side.uc.reg_read(reg)
        side.uc.reg_write(reg, initial ^ 1)
        pages = [emu.SCR_BASE+emu.SCR_SIZE, emu.UNRES_BASE, emu.IMP_BASE, emu.SENTINEL]
        expected = [side.read(p, 1) for p in pages]
        for p in pages:
            self.assertTrue(side.write(p, b"z"))
        side.reset()
        with self.subTest("flags"):
            self.assertEqual(side.uc.reg_read(reg), initial)
        with self.subTest("reserved pages"):
            self.assertEqual([side.read(p, 1) for p in pages], expected)
