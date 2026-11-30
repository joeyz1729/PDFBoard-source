"""Collect pinned upstream license texts into a NEW review directory (not a package).

This is a materials collection step, not a complete licensing audit or SBOM.
Uses only the Python standard library. Does not modify any existing delivery.
"""
import argparse
import hashlib
import json
import pathlib
import urllib.request
from datetime import datetime, timezone

SOURCES = {
    "brotli-1.1.0/LICENSE.txt": "google/brotli/v1.1.0/LICENSE",
    "openssl-1.0.2/LICENSE.txt": "openssl/openssl/OpenSSL_1_0_2/LICENSE",
    "double-conversion-reference/LICENSE.txt": "google/double-conversion/v3.3.1/LICENSE",
    "qt-6.9.1/LGPL-3.0.txt": "qt/qtbase/v6.9.1/LICENSES/LGPL-3.0-only.txt",
    "qt-6.9.1/GPL-3.0.txt": "qt/qtbase/v6.9.1/LICENSES/GPL-3.0-only.txt",
    "qt-6.9.1/Qt-GPL-exception-1.0.txt": "qt/qtbase/v6.9.1/LICENSES/Qt-GPL-exception-1.0.txt",
    "openssl-3.5.4/LICENSE.txt": "openssl/openssl/openssl-3.5.4/LICENSE.txt",
    "openssl-3.0.15/LICENSE.txt": "openssl/openssl/openssl-3.0.15/LICENSE.txt",
    "openssl-1.0.2t/LICENSE.txt": "openssl/openssl/OpenSSL_1_0_2t/LICENSE",
    "icu-74.2/LICENSE.txt": "unicode-org/icu/release-74-2/LICENSE",
    "freetype-2.12.1/LICENSE.txt": "freetype/freetype/VER-2-12-1/LICENSE.TXT",
    "freetype-2.12.1/FTL.txt": "freetype/freetype/VER-2-12-1/docs/FTL.TXT",
    "freetype-2.12.1/GPLv2.txt": "freetype/freetype/VER-2-12-1/docs/GPLv2.TXT",
    "libjpeg-turbo-3.0.1/LICENSE.md": "libjpeg-turbo/libjpeg-turbo/3.0.1/LICENSE.md",
    "libjpeg-turbo-3.0.1/README.ijg": "libjpeg-turbo/libjpeg-turbo/3.0.1/README.ijg",
    "xz-5.4.4/COPYING.txt": "tukaani-project/xz/v5.4.4/COPYING",
    "libtiff-4.6.0/LICENSE.md": "https://gitlab.com/libtiff/libtiff/-/raw/v4.6.0/LICENSE.md",
    "zlib-1.2.11/README.txt": "madler/zlib/v1.2.11/README",
    "zlib-1.3/LICENSE.txt": "madler/zlib/v1.3/LICENSE",
    "zstd-1.5.7/LICENSE.txt": "facebook/zstd/v1.5.7/LICENSE",
    "quazip/LGPL-2.1.txt": "https://www.gnu.org/licenses/old-licenses/lgpl-2.1.txt",
    "harfbuzz-11.3.3/COPYING.txt": "harfbuzz/harfbuzz/11.3.3/COPYING",
    "libpng-1.6.39/LICENSE.txt": "pnggroup/libpng/v1.6.39/LICENSE",
    "openjpeg-2.5.0/LICENSE.txt": "uclouvain/openjpeg/v2.5.0/LICENSE",
    "pcre2-10.46/LICENCE.md": "PCRE2Project/pcre2/pcre2-10.46/LICENCE.md",
    "bzip2-1.0.8/LICENSE.txt": "https://sourceware.org/git/?p=bzip2.git;a=blob_plain;f=LICENSE;hb=bzip2-1.0.8",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=pathlib.Path, required=True)
    parser.add_argument("--only", choices=list(SOURCES), action="append", help="Collect only these entries into a new directory")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    records = []
    for name, upstream in SOURCES.items():
        if args.only and name not in args.only:
            continue
        url = upstream if upstream.startswith("https://") else "https://raw.githubusercontent.com/" + upstream
        row = {"file": name, "url": url}
        try:
            with urllib.request.urlopen(url, timeout=30) as response:
                data = response.read()
            text = data.decode("utf-8")
            if len(data) < 100 or "<html" in text.lower() or "<!doctype html" in text.lower():
                raise ValueError("Not a license text")
            path = args.output / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
            row.update(status="collected", bytes=len(data), sha256=hashlib.sha256(data).hexdigest())
        except Exception as exc:
            row.update(status="unresolved", error=str(exc))
        records.append(row)
        print(name + ": " + row["status"], flush=True)
    report = {"createdUTC": datetime.now(timezone.utc).isoformat(),
              "completeLicenseAudit": False, "files": records}
    (args.output / "collection.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return int(any(r["status"] != "collected" for r in records))


if __name__ == "__main__":
    raise SystemExit(main())
