# 历史归档：不作为当前操作依据

以下原文保留历史行为与本机证据，可能含已失效路径、功能和测试数量。当前入口见 [项目首页](../../README.md)、[当前状态](../../PROJECT-STATUS.md) 和 [开发指南](../../DEVELOPMENT.md)。文中旧相对路径按原仓库根目录解释。

---

# PDFBoard Windows development

## Reproduce the current build

Validated 2026-10-07 on Windows 11 x64 with OpenBoard 1.7.7 source.

- Source baseline commit: `88e75cd`.
- Visual Studio 2022 Build Tools, MSVC 14.44.35207, Windows SDK 10.0.26100.0.
- Qt 6.9.1 `msvc2022_64`: base, qt5compat, qtmultimedia, qtwebengine, qtwebchannel, qtpositioning, qtimageformats, qtshadertools, qtserialport.
- Sibling `OpenBoard-ThirdParty` repository at `85a0ce6cc7660ea5b439d936c8fe8667580cbbb2`.
- Toolchain locations expected by `scripts/build-windows.cmd`: workspace `.tools/VSBuildTools` and `.tools/Qt/6.9.1/msvc2022_64`.
- The script builds QuaZip with `QT+=core5compat`, then the application. Run it from a Windows terminal; no global environment changes are needed.
- Executable: `build/win32/release/product/OpenBoard.exe`. The preview staging script renames it to `PDFBoard.exe`.
- Four existing LNK4217 warnings come from the CFF adaptor; they also occur in the unmodified baseline.

## Development runtime

Run `scripts/stage-windows.ps1` after a successful build. This development-only staging step reuses the installed OpenBoard 1.7.7 runtime and resources from `C:/Program Files/OpenBoard`, keeping its notices. It does not change the installed application.

Default app directory: workspace `PDFBoard`; separate settings data: workspace `preview-data`. Run `PDFBoard/PDFBoard.exe`. `--classic-ui` restores the upstream interface for comparison, using PDFBoard's separate data.

This is not yet a standalone installer. A reproducible clean-machine deployment and dependency/license inventory remain phase 6 work. The new application name isolates settings and working documents from OpenBoard.

## Baseline evidence

Workspace `build-baseline` contains the original executable, build logs, isolated runtime/data, exported PDF and page-one rendering. Baseline executable SHA256:

`8F95F0AB95BB4FC1FFECCF4967935A17AD7DD7F93F0C77CC972072944A53711A`

The private teaching PDF is deliberately not committed to source control.

## Lasso integration regression

After the normal build, run `scripts/build-tests.cmd` from the source root. It links a separate `PDFBoardTests.exe` against the application objects, with a test-only entry point. Normal PDFBoard has no test entry point.

Stage a separate runtime with `scripts/stage-windows.ps1 -Destination D:\PDFBoard\lasso-test-runtime -DataDirectory D:\PDFBoard\lasso-test-data`, then copy `build/win32/release/product/PDFBoardTests.exe` over that runtime's `PDFBoard.exe`. Run it. The harness refuses to modify documents unless the data directory ends with `/lasso-test-data`; it uses synthetic strokes and emits `lasso-results.json` there, exiting 0 on success and 2 on failed assertions.

Tests send Qt input events to the real board viewport and exercise the real selection/editing and undo code. They are not a substitute for device-level touch testing. Regenerate the normal build with `scripts/build-windows.cmd` before staging the ordinary preview.

## Classroom tool regression

The separate `PDFBoardTests.pro` / `scripts/build-tests.cmd` executable now exercises the classroom presets, dashed ink, shapes, partial eraser, laser timing, A4 templates, lasso captures and PDF export in addition to the lasso/rotation suite. It refuses to run unless the data directory ends with `lasso-test-data`; do not run the test executable against personal notes. With the coach's reference PDF available at `a local reference PDF`, 67 checks were run and passed on 2026-10-08. The reference import/export checks are skipped when that optional local file is absent.

Reports and artifacts in `D:/PDFBoard/lasso-test-data`: `lasso-results.json`, incremental `classroom-progress.json`, `classroom-tools.pdf` (synthetic template/shape document), and `reference-with-insert.pdf` (68 pages). Independent `pdfinfo` and `pdftoppm` validation confirmed A4 sizes and visually checked the exported vector tools, paper grids and pasted reference crop. The ordinary preview executable has no test startup hook.


Touch trial staging: run `scripts/stage-windows.ps1 -Destination D:\PDFBoard\PDFBoard-seewo-trial -UseDefaultDataDirectory` after the normal build. This omits the developer-machine DataDirectory override, uses Qt AppLocalDataLocation for notes and bundles MSVC x64 CRT from the pinned local VS redist directory. Copy the entire staged folder. This is a development trial package, not a clean-machine-validated installer.

The integration executable also includes `tests/TouchIntegration.h`: native QTouchEvent sequences are delivered to the real viewport, with an artificial QPointingDevice. Current full run: 119 checks passed, including 20 touch checks. This does not replace physical touchscreen validation.

## CJK runtime data and touch revisions (2026-10-12)

The application requires `resources/poppler-data` alongside the executable. `stage-windows.ps1` copies the vendored Poppler 0.4.12 data (official source URL, SHA256 and license notices are retained in that directory). Existing runtime packages must receive this directory when upgrading their EXE. Missing CID/CMap data caused invisible embedded Chinese glyphs in the supplied lecture PDFs.

Latest isolated integration run passed 186 checks, including two-finger mode locking, large-contact temporary erasing and restoration, minimize, fit-width, and 59-page CJK rendering/import/export coverage. Local CJK samples are copied to `D:/PDFBoard/tmp/cjk/algebra.pdf` and `geometry.pdf`; those sample checks are conditional on availability. Qt gui-private is used only by the test target to synthesize contact areas; production code uses public touch-event APIs. Physical device calibration remains necessary.

## Versioned delivery (2026-10-13)

Current version is defined in `src/core/UBPDFBoardVersion.h`. The Windows resource and About dialog use this header; staging reads it into build-manifest.json. Tags use `v<version>`; portable artifacts use `PDFBoard-v<version>-windows-x64.zip`. Upstream version.txt remains 1.7.7 for format compatibility. Local runtime is `../PDFBoard`; archived previews are in `../archive`; release ZIPs are in `../releases`.
