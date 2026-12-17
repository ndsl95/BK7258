"""Recalculate both archived experiments and reject unusable windows."""
import unittest
from pathlib import Path
from tap_report import parse, report

DATA = Path(__file__).resolve().parents[3]/'performance/starry-night/data'


class TestWindows(unittest.TestCase):
    def setUp(self):
        self.lines = (DATA/'scene5.txt').read_text(encoding='utf-8').splitlines()

    def test_historical(self):
        older = (DATA/'scene2.txt').read_text(encoding='utf-8').splitlines()
        self.assertEqual(report(list(parse(older)))[:3], ['40.034', '59.973', '29.999'])

    def test_regular_and_delayed(self):
        rows = list(parse(self.lines))
        self.assertEqual(len(rows), 7)
        normal = [r for r in rows if r['mode'] in (2, 3)]
        self.assertEqual(report(normal)[:3], ['40.049', '60.001', '30.038'])
        self.assertTrue(all(r['gap']['over25'] == 0 and not r['late'] for r in normal))
        self.assertEqual(rows[1]['trace']['delayed_changes'], 9)
        self.assertEqual(rows[1]['late'], 18)

    def test_scan_guard(self):
        rows = list(parse((DATA/'scene6.txt').read_text(encoding='utf-8').splitlines()))
        self.assertEqual(report(rows)[:3], ['40.049', '60.001', '29.988'])
        stress = list(parse((DATA/'scene6-mixed.txt').read_text(encoding='utf-8').splitlines()))
        self.assertEqual([r['gap']['over25'] for r in stress], [8, 7])

    def test_bad_windows(self):
        end = self.lines.index('TAP_DONE mode=2')
        sample = self.lines[:end+1]
        for lines in (sample[:-1], ['TAP_ABORT'], ['Assert at: task']+sample, ['LATENCY invalid=0'],
                      ['overflows=1']+sample, ['DASH_PAGE page=7']+sample,
                      [s.replace('matched=600/601', 'matched=602/601') for s in sample],
                      [s.replace('p50=16875', 'p50=99999') for s in sample]):
            with self.assertRaises(ValueError):
                list(parse(lines))


if __name__ == '__main__':
    unittest.main()
