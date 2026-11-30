"""Decode the local VM harness log without dumping encoded payloads to console."""
import argparse
import base64
import hashlib
import json
import re
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("serial", type=Path)
parser.add_argument("--output", required=True, type=Path)
args = parser.parse_args()
args.output.mkdir(parents=True, exist_ok=False)
raw = args.serial.read_bytes()
lines = raw.decode("utf-8", errors="replace").splitlines()
plain = []
decoded = []
images = []
runs = []
for line in lines:
    picture = re.fullmatch(r"SCREENSHOT_([A-Za-z0-9_-]+\.png)=(.*)", line)
    if picture:
        data = base64.b64decode(picture[2], validate=True)
        if not data.startswith(b"\x89PNG\r\n\x1a\n"):
            raise ValueError("Invalid screenshot PNG")
        name = str(len(images) + 1) + "-" + picture[1]
        (args.output / name).write_bytes(data)
        images.append(name)
        continue
    if line == "PDFBOARD-GUEST-READY" or line.startswith("EXPERIMENT_START="):
        runs.append({"Name": line, "Completed": False, "Errors": []})
    if runs:
        if line in ("BASELINE_PROBE_FINISHED", "EXPERIMENT_PROBE_FINISHED"):
            runs[-1]["Completed"] = True
        if line.startswith("HARNESS_ERROR="):
            runs[-1]["Errors"].append(line)
    for label in ("QT", "WIDGET", "APP"):
        prefix = label + "_LOG_BASE64="
        if line.startswith(prefix):
            name = label.lower() + "-" + str(len(decoded) + 1) + ".log"
            data = base64.b64decode(line[len(prefix):], validate=True)
            (args.output / name).write_bytes(data)
            decoded.append(name)
            break
    else:
        plain.append(line)
(args.output / "serial-summary.txt").write_text("\n".join(plain), encoding="utf-8")
result = {
    "SerialSHA256": hashlib.sha256(raw).hexdigest(),
    "Runs": runs,
    "LastRunCompleted": bool(runs) and runs[-1]["Completed"] and not runs[-1]["Errors"],
    "DecodedLogs": decoded,
    "DecodedImages": images,
    "Note": "Harness completion is not a product compatibility pass.",
}
(args.output / "extraction.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
print(json.dumps(result))
