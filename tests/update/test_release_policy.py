"""Offline release safety checks. Run with Python -I -S."""
import base64
import importlib.util
import json
import pathlib
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('policy', ROOT/'scripts/update/release_policy.py')
policy = importlib.util.module_from_spec(spec)
spec.loader.exec_module(policy)

def envelope(sequence):
    return json.dumps({'payload':base64.b64encode(json.dumps({'sequence':sequence}).encode()).decode()}).encode()

class ReleasePolicyTests(unittest.TestCase):
    def test_current_identity_and_notes(self):
        version, sequence = policy.identity()
        self.assertGreater(sequence, 0)
        self.assertIn('升级注意', policy.notes(version))

    def test_same_release_retry(self):
        data = envelope(10)
        policy.check_remote({'sequence':10}, data, data, data)

    def test_new_release(self):
        policy.check_remote({'sequence':11}, envelope(11), None, envelope(10))

    def test_immutable_version(self):
        with self.assertRaisesRegex(ValueError, 'immutable'):
            policy.check_remote({'sequence':11}, envelope(11), envelope(10), None)

    def test_no_downgrade(self):
        with self.assertRaisesRegex(ValueError, 'backwards'):
            policy.check_remote({'sequence':9}, envelope(9), None, envelope(10))

    def test_sequence_collision(self):
        with self.assertRaisesRegex(ValueError, 'another release'):
            policy.check_remote({'sequence':10}, envelope(10)+b' ', None, envelope(10))

    def test_missing_or_duplicate_notes(self):
        with tempfile.TemporaryDirectory() as folder:
            root = pathlib.Path(folder)
            p = root/'CHANGELOG.md'
            p.write_text('## 未发布\n', encoding='utf-8')
            with self.assertRaises(ValueError): policy.notes('1.0.0', root)
            p.write_text(('## 1.0.0 — 2026-10-16\n修复\n')*2, encoding='utf-8')
            with self.assertRaises(ValueError): policy.notes('1.0.0', root)

    def test_resource_version_mismatch(self):
        with tempfile.TemporaryDirectory() as folder:
            root = pathlib.Path(folder)
            (root/'src/core').mkdir(parents=True)
            (root/'src/core/UBPDFBoardVersion.h').write_text('#define PDFBOARD_VERSION "0.1.0-preview.11"\n#define PDFBOARD_VERSION_RC 0,1,0,10\n#define PDFBOARD_UPDATE_SEQUENCE 11', encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'resource version'): policy.identity(root)

if __name__ == '__main__': unittest.main()
