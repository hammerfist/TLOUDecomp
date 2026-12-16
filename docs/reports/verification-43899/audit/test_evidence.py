import unittest
from evidence import viewer, observation, join_replays
from followups import classification


class EvidenceTests(unittest.TestCase):
    def test_numeric_fields(self):
        rows = {'x':dict(address='x', size='2', study='1')}
        template = 'const data=[["x",2,1]],fields=["address","size","study"];'
        self.assertEqual(viewer(template, rows), 1)
        for html in (template.replace('2','3'), template.replace('2','"2"'),
                     template.replace(',1',',true'), template.replace('study','test'),
                     template.replace('["x",2,1]', ''), template + template):
            with self.subTest(html=html), self.assertRaises(ValueError):
                viewer(html, rows)

    def test_legacy_cutoff(self):
        r = dict(verdict='pass', returned='8', count='8', normal='1.0', budget='1',
                 category='', first_diff='')
        self.assertEqual(observation(r), ('cutoff','8','','',''))
        self.assertEqual(observation(dict(r,budget='0'))[0], 'full')
        self.assertEqual(observation(dict(r,budget='0',returned='7'))[0], 'pass')

    def test_replay_join(self):
        entry = dict(survey='a',address='x',compiler='t',seed='5',original_category='k',
                     replay_verdict='fail',replay_category='k',reproduced='1')
        expected = {('a','x','t'):('5','k')}
        self.assertEqual(join_replays([entry],expected.copy()),(1,[]))
        changed = dict(entry,replay_verdict='pass',reproduced='0')
        self.assertEqual(join_replays([changed],expected.copy()),(0,['x']))
        for entries in ([], [entry,entry], [dict(entry,seed='6')], [dict(entry,survey='b')],
                        [dict(entry,reproduced='0')], [dict(entry,original_category='other')]):
            with self.subTest(entries=entries), self.assertRaises(ValueError):
                join_replays(entries,expected.copy())

    def test_classification(self):
        r = dict(address='x', verdict='pass', normal='1.0', attempted='64', conclusive='64',
                 returned='64', memory_trials='64', budget='0', missed_reference='0', missed_object='0',
                 invalid_reference='0', invalid_object='0', full='1',eligible='1')
        self.assertEqual(classification(r), 'both clear')
        for field in ('missed_reference','missed_object','invalid_reference','invalid_object'):
            with self.subTest(field=field):
                altered = dict(r, **{field:'1'})
                with self.assertRaises(ValueError):
                    classification(altered)
                self.assertEqual(classification(dict(altered,eligible='0')), 'held')
        self.assertEqual(classification(dict(r,returned='63',full='0',eligible='0')), 'limited')
        self.assertEqual(classification(dict(r,verdict='fail',full='0',eligible='0')), 'difference')
