import csv
import io
import json
import unittest
from zipfile import ZipFile

from summary_check import GROUPS, check


def csv_text(rows):
    text = io.StringIO()
    writer = csv.DictWriter(text, fieldnames=rows[0].keys())
    writer.writeheader()
    writer.writerows(rows)
    return text.getvalue()


class SummaryTests(unittest.TestCase):
    def setUp(self):
        full = dict(address="0x1", size="5", inputs="baseline",
                    grade8="full", grade64="full", combined="full",
                    object_exact="23", checked_match="23+38", linked23_baseline="equal",
                    linked38_baseline="not-linked", linked_exact_baseline="23",
                    fixture="", study="", family="", fixture_note="",
                    review_hold="", independent64="both clear")
        for compiler in ("23", "38"):
            for n in ("8", "64"):
                for field, value in [("verdict", "full"), ("returned", n),
                                     ("normal", "1.0"), ("category", ""), ("seed", "")]:
                    full[f"{field}_{compiler}_{n}"] = value
        diff = dict(full, address="0x2", size="7", inputs="updated", grade8="difference",
                    combined="difference", object_exact="-", independent64="",
                    fixture="partial", study="3", family="math", fixture_note="sample",
                    category_23_8="test", verdict_23_8="fail", seed_23_8="3",
                    returned_23_8="2", normal_23_8="0.5")
        self.records = [full, diff]
        self.fixtures = [dict(address="0x2", study="3", result="partial", family="math", note="sample")]
        self.replays = [dict(address="0x2", compiler="23", seed="3", original_category="test",
                             replay_verdict="fail", replay_category="test", reproduced="1")]
        self.expected = {
            "all_normal_object": {"23": 1}, "bytes": {"total": 12, "exact": 5},
            "checked_match": {"23+38": 2}, "combined": {"full": 1, "difference": 1},
            "eight": {"full": 1, "difference": 1}, "full_review": {"unflagged": 1},
            "holds": {}, "independent64": {"both clear": 1}, "linked_baseline": {"23": 2},
            "object_exact": {"23": 1, "-": 1},
            "strongest": {"addresses": 1, "object_exact": 1, "linked_baseline": 1},
            "structured": {"partial": 1}, "transition": {"full to full": 1, "difference to full": 1},
            "wide": {"full": 2}
        }

    def run_check(self):
        data = io.BytesIO()
        with ZipFile(data, "w") as archive:
            archive.writestr("verification.csv", csv_text(self.records))
            archive.writestr("verification.json", json.dumps({"counts": self.expected}))
            archive.writestr("structured.csv", csv_text(self.fixtures))
            archive.writestr("replays.csv", csv_text(self.replays))
        return check(data)

    def test_complete(self):
        self.assertEqual(self.run_check(), dict(counts=self.expected, replays=1, reproduced=1))

    def test_each_group_checked(self):
        for group in GROUPS:
            with self.subTest(group=group):
                self.expected[group]["extra"] = 1
                with self.assertRaisesRegex(ValueError, group):
                    self.run_check()
                del self.expected[group]["extra"]

    def test_reject_boolean_as_count(self):
        self.expected["strongest"]["addresses"] = True
        with self.assertRaisesRegex(ValueError, "strongest.addresses"):
            self.run_check()

    def test_duplicate_address(self):
        self.records.append(self.records[0])
        with self.assertRaisesRegex(ValueError, "duplicate address"):
            self.run_check()

    def test_normal_coverage(self):
        self.records[0]["normal_23_8"] = "0.95"
        with self.assertRaisesRegex(ValueError, "inconsistent full"):
            self.run_check()

    def test_recompute_grades(self):
        self.records[1]["verdict_23_8"] = "agree-partial"
        with self.assertRaisesRegex(ValueError, "incorrect grade"):
            self.run_check()

    def test_missing_followup(self):
        self.records[0]["independent64"] = ""
        with self.assertRaisesRegex(ValueError, "follow-up scope"):
            self.run_check()

    def test_invalid_claim(self):
        self.records[0]["independent64"] = "held"
        with self.assertRaisesRegex(ValueError, "unconfirmed"):
            self.run_check()

    def test_structured_disagreement(self):
        self.fixtures[0]["result"] = "full"
        with self.assertRaisesRegex(ValueError, "structured"):
            self.run_check()

    def test_false_reproduction(self):
        self.replays[0]["replay_category"] = "different"
        with self.assertRaisesRegex(ValueError, "incorrect replay status"):
            self.run_check()

    def test_duplicate_replay(self):
        self.replays.append(self.replays[0])
        with self.assertRaisesRegex(ValueError, "inconsistent replay"):
            self.run_check()

    def test_updated_exclusion(self):
        self.records[0]["inputs"] = "updated"
        self.expected["strongest"]["linked_baseline"] = 0
        self.assertEqual(self.run_check()["counts"], self.expected)

    def test_hold_excludes_primary_pass(self):
        self.records[0]["review_hold"] = "review"
        self.expected.update(full_review={"held": 1}, holds={"full": 1}, strongest={})
        self.assertEqual(self.run_check()["counts"], self.expected)

    def test_bad_zip(self):
        with self.assertRaisesRegex(ValueError, "invalid report"):
            check(io.BytesIO(b"broken"))


if __name__ == "__main__":
    unittest.main()
