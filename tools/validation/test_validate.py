"""Unit tests of the local framework, using temporary inputs and fake commands."""
import importlib.util
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

spec = importlib.util.spec_from_file_location('validate', Path(__file__).with_name('validate.py'))
v = importlib.util.module_from_spec(spec)
spec.loader.exec_module(v)


class ValidationTests(unittest.TestCase):
    def test_plans(self):
        quick = dict(v.plan('Quick'))
        dev = dict(v.plan('Development'))
        release = dict(v.plan('Release'))
        self.assertLess(quick.keys(), dev.keys())
        self.assertLess(dev.keys(), release.keys())
        self.assertEqual({n for n in release if n.startswith('build-')},
                         {'build-lan', 'build-vpn', 'build-maintenance'})

    def test_fingerprint(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            a = p / 'input'
            a.write_text('one')
            first = v.fingerprint([p], {'tool': '1'})
            self.assertEqual(first, v.fingerprint([p], {'tool': '1'}))
            self.assertNotEqual(first, v.fingerprint([p], {'tool': '2'}))
            a.write_text('two')
            self.assertNotEqual(first, v.fingerprint([p], {'tool': '1'}))
            a.write_text('one')
            (p / 'new').touch()
            self.assertNotEqual(first, v.fingerprint([p], {'tool': '1'}))

    def test_results(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            command = [sys.executable, '-c', 'print("ok")']
            bad = [sys.executable, '-c', 'print("failure");raise SystemExit(3)']
            with patch.object(v, 'CACHE', p), patch.object(v, 'safe_key', return_value='a'):
                self.assertEqual(v.run_task('test', command, p, 'a')['status'], 'passed')
                self.assertEqual(v.run_task('test', command, p, 'a')['status'], 'reused')
                self.assertEqual(v.run_task('test', command, p, 'a', True)['status'], 'passed')
                self.assertEqual(v.run_task('test', bad, p, 'a')['exit'], 3)
                self.assertIn('failure', v.run_task('test', bad, p, 'a')['failure_tail'])
                self.assertEqual(v.run_task('test', command, p, 'b')['status'], 'inputs changed')
                self.assertEqual(v.run_task('test', command, p, 'a')['status'], 'passed')

if __name__ == '__main__':
    unittest.main()
