"""Guard against an earlier successful VM run hiding the current run's failure."""
import base64
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

SCRIPT = Path(__file__).with_name("extract-guest-log.py")


class GuestLogTests(unittest.TestCase):
    def run_extract(self, text, root):
        source = root / "serial.log"
        source.write_text(text, encoding="utf-8")
        result = subprocess.run([sys.executable, str(SCRIPT), str(source), "--output", str(root / "out")],
                                capture_output=True)
        return result

    def test_prior_completion_does_not_hide_current_failure(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            result = self.run_extract("PDFBOARD-GUEST-READY\nBASELINE_PROBE_FINISHED\n"
                                      "EXPERIMENT_START=new\nHARNESS_ERROR=write failed\n", root)
            self.assertEqual(result.returncode, 0)
            report = json.loads((root / "out/extraction.json").read_text())
            self.assertFalse(report["LastRunCompleted"])
            self.assertEqual(len(report["Runs"]), 2)
            self.assertTrue(report["Runs"][0]["Completed"])

    def test_completed_experiment_decodes_exact_utf8(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            payload = "缺少接口\nerror=127".encode("utf-8")
            result = self.run_extract("EXPERIMENT_START=new\nQT_LOG_BASE64="
                                      + base64.b64encode(payload).decode()
                                      + "\nEXPERIMENT_PROBE_FINISHED\n", root)
            self.assertEqual(result.returncode, 0)
            self.assertEqual((root / "out/qt-1.log").read_bytes(), payload)
            report = json.loads((root / "out/extraction.json").read_text())
            self.assertTrue(report["LastRunCompleted"])

    def test_broken_payload_is_not_a_report(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            result = self.run_extract("PDFBOARD-GUEST-READY\nQT_LOG_BASE64=broken!\n", root)
            self.assertNotEqual(result.returncode, 0)
            self.assertFalse((root / "out/extraction.json").exists())

    def test_output_directory_is_never_reused(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "out").mkdir()
            marker = root / "out/keep.txt"
            marker.write_text("prior evidence")
            result = self.run_extract("PDFBOARD-GUEST-READY\n", root)
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(marker.read_text(), "prior evidence")


if __name__ == "__main__":
    unittest.main()
