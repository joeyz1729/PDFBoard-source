# 历史开发记录（不作为当前状态页）

此文件按时间保留实现过程，其中部分功能、路径、计划和验收数字已过时。当前事实见 [PROJECT-STATUS.md](PROJECT-STATUS.md)，构建步骤见 [DEVELOPMENT.md](DEVELOPMENT.md)。下文保留原始记录，不表示旧行为仍有效。

---

# PDFBoard implementation status

Updated: 2026-10-07. This is an implementation record, not a claim that all seven phases are finished.

## Phase 1 — baseline verified

- Original source preserved in Git; Windows build succeeded.
- Imported the user's 67-page `IMO-AG-S3(1).pdf` into the isolated baseline runtime.
- Added a black stroke in the blank area of page one; undo removed it and redo restored it.
- Partial erasure removed the middle, preserving the two ends.
- Switched to page two and confirmed its distinct content.
- Quit and relaunched the baseline; opened the saved document from its library and confirmed both stroke fragments and PDF background remained.
- Exported `build-baseline/baseline-annotated.pdf`: 67 pages, 28,146,534 bytes. Rendered page one independently with Poppler and visually confirmed the annotations and erasure gap.
- Observed upstream behavior: document library and PDF render may briefly show blank/loading states; changing active pages resets the shared undo stack. These are not introduced by PDFBoard.

## Phase 2 — runnable preview; primary file workflow verified

- Separate PDFBoard application identity and development data directory.
- Bottom classroom toolbar; left/right position options; shared pen, eraser, highlighter, selection, line, capture, pointer, hand, colors, widths, undo/redo and page actions.
- Explicit zoom controls and collapsible thumbnail panel retained.
- Hidden legacy toolbars, floating pen palette and resource library. Shared modules remain compiled.
- Direct open PDF/UBZ, recent files, save/Save As UBZ and PDF export.
- Local notes menu exposes auto-saved working documents without entering the legacy library.
- Ctrl+S now saves notes instead of conflicting with the upstream snap-to-grid shortcut.
- Packaging waits for queued scene writes; orderly shutdown drains the persistence queue. This does not yet provide comprehensive disk-error reporting or crash recovery.
- Export stages output before using QSaveFile to atomically replace the destination; file signature is checked first. This is basic output validation, not exhaustive PDF validation.
- Build succeeds; the preview launches with the simplified interface.
- Verified on the simplified UI: direct import of the 67-page sample, red pen, save UBZ, restart and restore the working document through Local Notes, add another stroke and save with Ctrl+S, export PDF.
- `build-baseline/phase2-note.ubz`: ZIP integrity check passed, 67 SVG pages and embedded source PDF. This is working-document restart verification, not yet a moved-package reimport test.
- `build-baseline/phase2-annotated.pdf`: 67 pages, 28,146,762 bytes; independent Poppler rendering of page one shows both added red strokes in the expected positions.
- Pending before phase 2 acceptance: left/right and narrow-screen toolbar layout, moved UBZ reimport, selection/state regressions. Side positions currently use native toolbar overflow and need classroom-oriented refinement.

## Remaining phases

### Two-level toolbar follow-up (2026-10-07)

- Primary toolbar now contains tool switching and document/navigation actions.
- Context toolbar shows pen/line/highlighter colors and three existing widths, or three directly accessible eraser sizes. Color buttons use swatches without numbered labels.
- Uses existing persistent pen/marker/eraser presets; editing custom preset values and combined width/dash presets are still pending.
- Windows build and native UI checks passed: pen/eraser/highlighter switching, large eraser selection, independent pen/highlighter width state, red color selection and red stroke drawing. Selection hides the context row.
- Known refinement: hiding the context row changes the available canvas size. Left/right and narrow-screen layouts still require validation.

### Lasso selection follow-up (2026-10-07)

- Selector is now a freehand lasso in PDFBoard; the classic UI retains the upstream selector.
- Dashed blue trajectory is a view overlay, never document content. Release closes the region and selects fully enclosed editable strokes/images/text/groups; PDF background and locked objects are excluded.
- Drag inside the selected bounds moves the selected objects together. The contextual toolbar offers copy/cut/paste/delete/deselect; moving, cutting and deleting a selection form single undo steps.
- Esc, loss of focus or a page/tool change cancel an unfinished gesture; canceled movement restores initial positions.
- Separate real-viewport Qt integration executable passed 12 checks: synthetic ink creation, inside/outside selection, partial-stroke exclusion, zoom mapping, Esc cancellation, multi-item drag, one-step move undo, copy/paste, delete/undo and cut/paste.
- Tests use synthetic mouse sequences, not hardware touch. Touch feel and additional image/group/background scenarios remain manual/device regression work.

### Unified selection frame (2026-10-07)

- Removed the per-object gray selection overlays and hid legacy delegate frames/buttons in PDFBoard. Classic UI behavior remains available.
- One view-only dashed outline encloses the whole selection, with four proportional scale handles and one rotation handle above the top edge. No frame or handles are saved/exported.
- Dragging inside moves the selection. Scaling uses the opposite corner as anchor; rotation uses the shared center. Each gesture is one undo step; Esc restores the starting transforms.
- Expanded integration regression: all 18 checks passed, including absence of legacy controls for single/multiple selection and group scale/rotation with undo. Inspected the rendered selection preview: one unfilled outline, four corners and rotation handle, with no local gray boxes.
- Target-device handle size/touch feel still needs validation.

### Oriented selection frame fix (2026-10-08)

- Preserve the selection's initial rectangle in a selected member's local coordinates; transform that rectangle with the content instead of recalculating an axis-aligned bounding box during rotation.
- Corner identities, side lengths and rotation handle direction survive release, subsequent transformations and undo/redo. A new lasso selection establishes a new reference frame.
- Display frame angle beside the rotation handle; while rotating, show a light reference spoke for the gesture's starting direction.
- All 24 real-viewport input checks passed. Added 45-degree corner/side invariants, scaling an already rotated selection, a second rotation, and frame orientation after undo/redo. Visually inspected the rotated outline and angle label.

### Cardinal snapping and subset selection (2026-10-08)

- Removed the angle label. Rotation snaps within 5 degrees of the frame's four cardinal orientations; other angles remain free.
- Renamed the contextual deselect action to “重新圈选”, allowing a smaller lasso inside the previous selection after clearing it. Each newly written stroke remains independently selectable; selections do not permanently group strokes.
- All 31 real-viewport integration checks passed, including all four snap directions, unsnapped 12-degree rotation, clearing a larger selection and selecting two strokes, and unchanged transforms for the excluded third stroke. Inspected the rendered frame without an angle label.
- Selection still requires complete strokes inside the lasso; explicit legacy groups remain atomic. Tests use synthetic mouse input, not physical touchscreen validation.

3. Remaining: dashed strokes, whole-stroke eraser and page templates/insertion semantics with persistence and undo; broaden lasso regression.
4. Mathematical shapes, content-based crop workflow and fading laser trails.
5. Continuous pages, viewport-driven loading, unified multi-touch and session undo across pages.
6. Recovery/reliability, internal module removal, clean-machine installer and licensing inventory.
7. Real Seewo classroom validation. No actual multi-touch or classroom session is claimed as tested.

Optional hold-to-shape recognition follows the stable core. Existing Goodnotes PDF ink remains background content.

### Partial-overlap lasso selection (2026-10-08)

- Replaced full containment with intersection against actual ink geometry. Any overlapping portion selects the entire stroke; empty space inside its bounding box does not select it. Rotation behavior is unchanged.
- All 33 integration checks passed, including partial overlap of two strokes, a small lasso crossing only the middle of one stroke, and bounding-box empty-space rejection. No physical touch validation claimed.

### Classroom tools and editable presets (2026-10-08)

- Pen and highlighter each have three independent, persistent color/width/solid-or-dashed presets. The active slot is edited directly; shapes share the pen preset.
- Dashed freehand and line/rectangle/circle/ellipse use stroked vector contours grouped as native strokes. They retain lasso, transform, partial erase, undo and SVG/PDF support; solid freehand retains the upstream smoothing path.
- Six A4 templates (portrait/landscape x plain/ruled/grid), before/after insertion and remembered template choice. Optional physical paper dimensions are copied and stored as SVG namespace attributes, so PDF sizes do not depend on monitor DPI. Older scenes fall back to upstream dimensions.
- Lasso screenshot uses the trajectory's bounding rectangle, including PDF-only regions. High-quality scene rendering at four pixels per unit, capped at 4096 pixels per side; supports annotation inclusion, clipboard image, current-page paste and template-dialog/new-page paste. Screenshot controls moved under lasso.
- Laser is view-only, shared with display view: held trails persist, released trails fade over two seconds; never serialized, exported or added to undo.
- Fixed an upstream undo-cleanup assumption: generic Qt macros must not be statically cast to UBUndoCommand. This prevented crashes when switching pages after lasso edit macros. Before-page insertion now updates the old active index before subsequent saves; queued initial writes are drained before template persistence.
- All 67 real-viewport integration checks passed: existing lasso/rotation, independent disk-backed presets, actual solid pen color/marker transparency, dashed contours/undo/partial erase, four shapes, transformed SVG reload, held/released laser timing and capture exclusion, all six templates, retained annotated page after preceding insertions, screenshot paste, and PDF export.
- Reference sample verification: imported 67-page IMO-AG-S3(1).pdf; captured the PDF-only region, verified annotation toggle, added a dashed line, inserted A4 landscape and pasted the crop; exported 68 pages. Independent Poppler checks confirm original Letter pages remain Letter and inserted page is 841.89 x 595.276 pt (A4). Independently rendered and visually inspected shape, question, ruled and grid pages.
- Native preview launched; inspected three-slot toolbar and insert-page dialog. Test outputs live outside the source tree in D:/PDFBoard/lasso-test-data. No real Seewo touch validation is claimed.
- Limits: page insertion has no undo; changing pages still clears edit history. Capture is a raster image with a bounded resolution. Side/narrow layouts and touchscreen control sizing need target-device refinement. Continuous scroll, multitouch, shape recognition, installer and long-session reliability remain later work. Whole-stroke eraser was explicitly deferred by the user.


### Goodnotes-style presets, shared laser and finite paper (2026-10-08)

- Primary tools are lasso, pen, eraser and laser. Existing highlighter, shapes and hand are available under File / Other tools.
- Three persistent width/style slots are separate from the visible color palette. Selecting a slot preserves color; clicking the active slot opens its width/solid-dashed editor. Pen and marker colors remain independent; old selected-slot colors migrate once.
- All remaining laser paths share one opacity and release clock. Drawing or holding restores the entire group; release fades it over two seconds. Fully expired paths never return.
- Paper backgrounds and content are clipped to actual page bounds; exposed viewport is gray. Outside-page mouse presses, erasing and lasso starts are ignored. Both native solid and custom dashed ink are clipped; selection transforms cannot move content beyond the page. Export bounds stay fixed; fit-page leaves a gray margin.
- All 79 integration checks passed, including shared laser timing, independent preset colors, finite background rendering, outside input rejection, solid/dashed clipping, original lasso/transform regressions, 67-page reference import and 68-page mixed-size PDF export. Tests use mouse input sequences; physical touchscreen behavior remains unverified.
- This remains a single-page viewport; continuous scrolling and multi-touch are later work. Existing annotations outside old paper bounds are hidden/clipped rather than deleted.
- Native preview verified: four primary tools, three line icons and independent color dots, active-slot settings popup, finite grid page with gray margins. Independent pdfinfo confirms 68 pages, original Letter and inserted landscape A4.


### Deferred user feedback (2026-10-08)

- Screenshot/crop workflow is unsatisfactory; user explicitly deferred investigation and changes. Revisit crop interaction and output after core page navigation. The four primary tools are accepted for now.


### Bounded classroom viewport (2026-10-08)

- Center paper independently on each axis when it fits. At higher zoom, constrain panning to paper edges plus a 32-screen-pixel margin. Zoom-out stops at fit-page scale.
- Apply the constraint to hand panning, scrollbar/wheel scrolling, zoom, center restoration and resize. Restore old view states with at least fit-page zoom, preventing old off-page positions from returning.
- All 85 integration checks passed. Six new checks cover extreme panning at fit scale, both zoomed edge limits, scrollbar scrolling, minimum zoom and restoring an off-page center. Existing 67-page reference import and mixed 68-page PDF export passed.
- Repeated integration runs now import uniquely named reference copies, avoiding an unrelated interactive duplicate-document replacement prompt. Test data remains separate from preview notes.


### Continuous vertical document and shared zoom (2026-10-08)

- Replace single-page navigation with a vertical layout, using lightweight SVG page-size metadata and 24 scene-unit inter-page gaps. Neighboring visible pages render through their original scenes; PDF content and ink remain separate and editable.
- All pages in a document share the viewport scale. Previous/next and thumbnail navigation preserve it. Wheel scrolling and middle-button/hand dragging navigate continuously; Ctrl+wheel zooms around the pointer, bounded by the document perimeter.
- Activate a visible page on pen-down without changing its screen position. Viewport-centered page tracking updates the page counter after scrolling. Per-page ink, selection and export coordinates remain local; page gaps cannot receive ink.
- Normal page navigation retains the session undo stack and original edited scene objects. Unmodified reading pages use bounded scene/visible-page caches; edited pages remain alive for undo. Save/export also persists inactive edited scenes. Document or structural changes clear the session history; page insertion undo remains unsupported.
- Laser trails retain their page coordinates and shared fading across active-page switches. Window resize preserves the common zoom ratio and reapplies document bounds.
- All 95 integration checks passed, including existing lasso/rotation/presets/eraser/laser/templates/export regressions, page gap geometry, shared scale when navigating both ways, screen-position continuity, adjacent-page input, middle-button pan, cross-page undo and inactive-page save/reload. The original 67-page PDF still exports as 68 pages with inserted A4.
- Native Windows preview opened a separate reference copy (continuous-reading-check). Verified real wheel scrolling across the first/second page boundary, both page contents visible and page counter following the viewport. No real multi-touch validation claimed; pinch/two-finger navigation remains later work. Screenshot refinement remains deferred at the user's request.


### Pen shape chooser (2026-10-08)

- Exposed shape selection in the pen secondary toolbar: freehand/curve, line, rectangle, square, circle and ellipse. Shape mode keeps the primary pen highlighted and shares ink presets. Square constrains equal sides.
- All 99 integration checks passed, including shape chooser visibility after layout, square geometry, pen/color state and returning to freehand. Curves are freehand, not control-point editing.


### Native touch navigation trial (2026-10-08)

- Inspected upstream input: pressure/tablet and horizontal swipe support exists, but no native two-finger continuous viewport navigation. The classroom viewport now accepts Qt touch events and arbitrates single-tool input versus stable two-contact navigation.
- Single touch reuses existing mouse/tool paths. Adding a second contact cancels the provisional native pen/eraser operation using an isolated rollback command; the user's undo/redo stack is untouched. Lasso transformations, dashed/shaped previews and laser previews also cancel. Navigation combines scale and translation around the finger center and observes existing document bounds.
- Contact IDs keep the pair stable when a third finger appears. Replacing a contact rebases the gesture; a remaining finger never resumes ink until all contacts lift. Coincident contacts avoid invalid scale. Stationary updates do not reapply transforms.
- TouchCancel, Escape, focus loss, window deactivation and tool/page switches cancel unfinished input. Synthesized mouse duplicates are ignored during touch and for 500 ms after completion; ordinary mouse input is retained. Long-press context menus are suppressed while touching the viewport.
- File / Touch diagnostics reports this run's native event count, maximum simultaneous contacts, navigation count and last device-reported capabilities. No trace capture or network reporting.
- All 119 integration checks passed: the prior 99 plus 20 native Qt touch-event sequence checks, covering ink commit, provisional ink/erase/selection rollback, redo preservation, pinch anchoring, third/replacement contacts, remaining-finger suppression, interruptions, duplicate mouse events, shape/laser cancellation and continuous page navigation. These are injected Qt events, not physical Windows touch hardware.
- Built D:/PDFBoard/PDFBoard-seewo-trial with Qt/resources, app-local MSVC x64 runtime, default per-user local application data (no developer D: data-path requirement), and Chinese trial instructions. The package starts and responds on the development PC. SHA256: F1E9EBF2F5042AB156441527D8961446E14CA25FBCF62E8771C0EA623D136013.
- Native UI automation failed with "foreground window did not report a process id" while trying to close the existing preview; it was left running, and the touch trial was delivered separately. The new diagnostics dialog has not been visually checked. Physical Seewo touch behavior and clean-machine compatibility remain unverified. No palm eraser, inertia or hold-to-shape recognition in this change.

## 2026-10-08：原生界面视觉整理

- 采用指定三个 design skill 的适用原则，设计取舍详见 UI-DESIGN.md。
- 统一 Tabler Outline 图标、白色工具表面、蓝色选中状态、中文字体、按钮间距及焦点反馈；保留两级工具与三档线型、独立颜色。
- 底部工具组居中，加入操作分组；文件菜单、预设编辑与插页对话框统一样式；旧缩放浮窗合并到适合页面按钮。
- 激光模式保留二级栏高度。Qt 样式会重算工具栏尺寸，使用横向专用样式约束消除切换跳动。
- 发布和测试构建成功；120 项回归通过（含 20 项模拟触摸、新增视口尺寸不变检查 2560×1272）。查看了真实四工具及 1280×800 渲染截图。
- 原生窗口自动化抓取遇到 no monitor found for window，重试提示 user input was detected，未继续操作用户窗口。本次视觉验收依靠测试程序真实 QWidget 截图，不宣称完成手工鼠标或实机触摸验收。
- 最终独立预览包 D:/PDFBoard/PDFBoard-ui-preview，数据 D:/PDFBoard/ui-preview-data；此前本机预览在收尾修正前已更新过，最终验收以独立预览包为准。学校试用包未替换。
- Tabler 图标 MIT 许可与固定来源记录随包保留。长按智能规整与截图改进继续延期。

## 工具栏位置切换暂缓
用户报告切换下方/左右位置后工具栏消失，重启恢复。按要求移除菜单入口，启动时强制下方并覆盖旧位置记录，暂不继续实现动态停靠切换。

### 暂时隐藏笔记功能
文件菜单仅保留 PDF 打开和“保存带批注的 PDF…”（Ctrl+S / Ctrl+Shift+S）。隐藏本机笔记、UBZ 保存/另存为和最近文件中的 UBZ；内部工作副本与恢复数据保留。保存 PDF 沿用既有原子导出流程，选择新的文件名，保留原讲义。PDF 中批注可见，但重新导入后作为页面内容，不承诺恢复为可编辑的独立笔画。

## 统一运行目录版本
用户关闭程序后，将最新二进制（无工具栏位置菜单、无笔记保存入口）同步到 PDFBoard-preview、PDFBoard-ui-preview、PDFBoard-ui-fixed 和 PDFBoard-seewo-trial，逐一校验 SHA256 一致。仅替换程序和图标许可、更新构建记录；各目录配置与数据目录未改动。

## 页面栏与清除本页批注（2026-10-08）
- 底部“缩略图”直接展开/收起左侧页面栏，不再显示旧的独立标签按钮；记住显示状态，展开时修复旧折叠宽度。
- 页面栏统一浅灰背景、蓝色选中框、中文页码、线条图标和滚动条，移除旧时钟。
- 橡皮二级栏新增“清除本页批注”，清除当前页笔画、荧光笔和数学图形，保留 PDF 背景、插入图片；一次撤销可恢复。导入 PDF 内已合并的旧批注属于背景，不能单独清除。
- 127 项检查通过，新增 PDF 保留、清除撤销重做和缩略图单次开合检查；实际截图已检查。四个已知运行目录已同步更新并校验二进制一致，数据配置未覆盖。

## 下拉框与插页弹窗视觉统一（2026-10-08）
- 显式绘制统一线条箭头和无凹凸效果的下拉区域；展开列表采用圆角边框、宽松选项间距和蓝色选中反馈，覆盖图形、线型和插页设置。
- 插页对话框增加宽度与边距，统一标签对齐，突出“插入”主按钮；原有选项及键盘操作保留。
- 使用真实 Qt 弹窗截图验证图形选单、A4 纸张选单和插页表单；127 项回归通过。

## 手形移动工具前置
一级工具组改为：移动、套索、画笔、橡皮、激光。点击“移动”后使用鼠标左键或单指拖动页面，不留下笔迹；点击画笔恢复书写。两种模式保持画布尺寸一致。隐藏“其他工具”菜单；图形继续从画笔二级栏选择，独立记号笔的界面入口暂时隐藏，底层功能保留。

## 空白页统一 A4
默认新建首页使用 A4 竖版（595×842 场景单位、595.2756×841.8898 PDF 点）；手动插页保留 A4 横竖选项。加载旧页时只转换无背景、无批注及图片的空白页；已有 A4 横版保留方向。带内容的旧白板页不变换，PDF 原页尺寸保留。
原计划自动缩放已有批注的迁移被自动审批拒绝，后改为仅处理完全空白页，未执行任何已有内容迁移。用户就迁移提问后已说明该范围。

默认方向调整：新建首页改为 A4 横版，插页弹窗默认选中 A4 横版，仍可手动选择竖版。已有页面不因默认方向变更而调整。


## Basic hold-to-shape — 2026-10-08

- One-second precise single-shot timer with 6-screen-pixel movement tolerance; only freehand Pen participates, including dashed presets.
- Local bounded geometric fitting for lines, circles, ellipses and rotated rectangles. No model or network dependency.
- Original native solid-ink pipeline remains; its provisional geometry is hidden during preview and restored before normal release. Dashed preview uses the existing custom path pipeline.
- Release first commits the original stroke, then an undo macro replaces it with persisted vector ink. One undo restores the original editable stroke; another removes it. Existing SVG/PDF geometry storage is reused without new document fields.
- Moving again resumes freehand. Touch navigation cancels both original provisional ink and recognition without consuming existing redo history.
- New isolated regression coverage includes geometry, actual timer delays, native mouse and synthetic QTouchEvent sequences, solid/dashed undo/redo, cancellation and PDF export. Real Seewo hardware remains unverified; tablet-specific events are outside this basic implementation.

Validation: 153/153 isolated integration checks passed on 2026-10-08, including 19 new hold-shape checks. Windows application and test builds succeeded. Preview screenshot inspected; synthetic touchscreen testing is not physical Seewo acceptance.

Hold interaction revision: recognition is latched until release/cancellation. Open paths use relaxed line fitting or one quadratic arc. Closed paths resize along their recognition frame with a fixed opposite corner; ellipse aspect ratio is adjustable. Dashed release preserves the original unresized ink for undo.
Validation for hold interaction revision: latest isolated run passed 135 checks, including relaxed straight lines, single quadratic arcs, latched recognition, dashed ellipse resizing and restoration of original ink. Windows builds passed; all four existing runtime binaries synchronized.

Closed-shape revision: detected rectangles now return page-axis-aligned geometry and identity resize frame. Added bounded triangle fitting from distant corners, validated against finite-edge residuals; preserves arbitrary triangle orientation without imposing equal sides or right angles. Existing closed-shape resize and undo/export pipeline reused.
Final closed-shape regression: 142 checks passed, including page-aligned rectangle edges, rough/right/rotated triangles, screen rounding, hold/resize/undo and PDF export. All four existing runtime binaries updated with identical SHA256.

Open-shape endpoint revision: recognized lines and quadratic arcs now keep their initial point fixed while the endpoint follows pointer displacement. A similarity transform of the original fitted path preserves relative curvature and avoids cumulative drift, including dragging through the starting point. Closed-shape resizing is unchanged. Added endpoint/collapse/reversal geometry checks plus actual mouse line/arc commit and undo tests.
Endpoint revision validation: 150 checks passed; Windows builds succeeded. All four runtime binaries updated and hashes verified. Physical Seewo touch validation remains pending.


## Touch preflight audit — 2026-10-08

- Consume final single-contact displacement delivered only in TouchEnd; unchanged stationary updates no longer repeatedly append zero-length ink/laser segments.
- Fix upstream smoothed-stroke release: append the actual endpoint to the stroke model before simplification, keeping the preview tail in committed geometry.
- Window Hide cancels active touch like deactivation/focus loss. Non-finite contact coordinates cancel before integer conversion. Suppress immediate post-touch context menus alongside synthesized mouse duplicates.
- Extended native-event regression covers release-only motion, hide/late release, tool change while down, missing primary contact, restart after cancellation, malformed coordinates, context menus and 30 mixed cancel/lift cycles. Existing touch eraser/selection rollback, pinch anchoring, third contact rebasing, hold recognition and cross-page tests retained.
- Source review cannot certify physical touchscreen drivers, palm recognition or classroom latency; existing hand-tool fallback and touch diagnostics remain available. Short on-device checklist added to PREVIEW-GUIDE.md.
Touch audit validation: 159/159 regression checks passed, including 30 repeated mixed touch sequences. Application and test builds succeeded. Four runtime binaries synchronized with matching SHA256; physical Seewo acceptance remains pending.

## 2026-10-12：一体机反馈修整

新增文件菜单最小化、独立适合宽度按钮。双指导航加入初始意图判定与单次操作锁定，抑制平移时距离抖动引发的缩放。大触点按 ellipseDiameters 短轴识别并临时使用中号橡皮，支持阈值、开关、诊断、抬手/取消恢复及单次撤销。橡皮宽度变更通知同步二级栏。

XPDFRenderer 显式加载随包发布的 Poppler 0.4.12 编码映射数据，修复用户提供的两份嵌入中文字体讲义缺字。数据来源、SHA256 和许可保存在 resources/poppler-data；无需改写原 PDF。发布脚本强制包含数据目录。

186 项集成回归检查全部通过，包括两份讲义共 59 页渲染、导入和批注导出；抽查渲染图及独立渲染后的导出页面中文、公式、图形和批注。人工触屏体验此前已由用户确认；本轮新手势锁定及大触点阈值尚需现场验证。侧边白板和图形识别优化不在本轮范围。

## 2026-10-12：U 盘字体抽样专项

599 份库存随机筛选 30 份文字 PDF、75 页，对照正式渲染器与独立 PDFium；29,906 个字符区域检查、每份文件至少一页人工预览。8 处候选全部排除缺字。本次抽样未发现新增字符缺失，测试详情见 tests/PDF-FONT-AUDIT.md。正式应用没有因本轮测试而修改。

## 2026-10-12：修复 PDF 合并失败与误导警告

纠正先前验收：两份女子奥赛讲义虽然能导出并显示中文，实际回退为图片，未保留文本。此次定位旧合并器不能解析部分现代 PDF 的交叉引用/对象结构，30 份抽样中 8 份复现。失败源在临时目录使用现有 Poppler 重写结构后重试，保留文字和矢量内容，不改原文件；一次导出每个源只处理一次。

导出使用 QSaveFile 在生成文件校验成功后替换目标，失败不先删除旧文件，返回真实结果；保留回退状态和异常详情供测试查询。仍不支持的文件保留明确图片回退提示，不再直接判断原文件损坏。

30 份、75 页带批注导出全通过，0 回退、0 警告；独立 PDFium 核验文字字符零缺失、页面尺寸和蓝色批注。两份完整讲义 59 页文字零缺失，186 项完整回归通过。详情见 tests/PDF-FONT-AUDIT.md。

## 2026-10-13：长按识别与中心缩放

闭合候选的首尾距离容许范围从图形最大边长的 25% 放宽到 45%，并去掉后续重复的 30% 拦截；仍需通过矩形、椭圆或三角形的几何拟合，避免任意轨迹直接封口。

画笔图形菜单统一为直线、矩形、圆、椭圆、自由书写／曲线；不再提供独立正方形类型，等边矩形仍作为矩形处理。长按识别后，闭合图形继续拖动时围绕识别结果的中心调整宽高；开放直线与单弧仍固定起点、拖动终点。停顿时间仍为一秒，撤销行为保持不变。

本轮最终 192 项集成检查全部通过，包括较大缺口的椭圆/矩形闭合、圆/椭圆/矩形实际拖动后的中心不动、菜单去重及原有直线/弧线端点调整、撤销、触摸和 PDF 导出。


## 2026-10-13：单一图形控制点编辑

套索选中一个新版创建的规则图形后，显示控制点：直线两端、单弧两端及曲线上中点、矩形四角及四边中点、圆/椭圆四个轴端点。控制点直接拖动，无须长按；拖动形状内部仍可整体移动。圆/椭圆从中心调整轴长，圆可拉成椭圆；轴外两个手柄用于旋转，保留四正方向吸附。多选维持原整体选框。

每次调整只占一个撤销步骤，保留颜色、宽度和虚实线。复制和内部保存重开保留控制点信息，导出 PDF 保留最终外观。旧版本图形、PDF 原内容和普通手写不提供这些控制点；局部擦除后的图形退回普通笔迹选择，撤销擦除后恢复控制点，避免调整时把擦掉的部分重新画出。三角形本轮仍使用整体选框。

237 项集成检查全部通过，覆盖端点/中点/边拖动、椭圆中心与旋转吸附、撤销重做、复制、保存重开、局部擦除失效与恢复、Escape 取消、真实 Qt 触摸事件序列和 PDF 导出。触摸事件序列不是希沃实机验收。


## 2026-10-13：希沃参考课堂布局

参考用户提供的希沃授课截图，使用已安装的 UI UX Pro Max 技能核对触摸目标、间距和状态反馈。底部工具栏分为三个白色圆角面板：左侧文件/最小化/缩略图，中间移动/套索/画笔/橡皮/激光与撤销重做，右侧翻页/页码/加页/整页/宽度。画笔和选区等二级工具位于中间上方，固定高度，切换工具不会改变画布尺寸。常用操作保留文字，选中状态采用浅绿色；缩略图选中颜色与菜单保持一致。整页和宽度使用不同图标。手动放大/缩小保留在文件菜单的视图缩放子菜单中。

工具面板保留在画布外，避免遮挡页尾；窗口小于 1150 逻辑像素时主工具单独一排，文件/页面操作放在下一排，避免按钮被挤入隐藏菜单。覆盖旧版 CSS 的固定高度、边距和虚线分隔样式。连续 PDF 页面、批注编辑和导出行为不变；不增加无限白板模式。

240 项回归检查通过，包括 1280/1024 窗口下各分区全部按钮可见、工具切换画布尺寸不变、触摸、图形控制点、保存和 PDF 导出。已检查真实 Qt 渲染截图；实际希沃设备触达体验待使用反馈。


## 2026-10-13：修复工具按钮按下时页面缩放

真实按下/保持/松开工具按钮会使自动计算高度的底栏短暂改变画布大小，触发视图重新适配；仅检查切换结束后的尺寸无法覆盖该问题。现在固定整个底栏、内部容器和各工具行的高度，只有宽/窄窗口布局切换会调整预留高度；同时显式覆盖按钮 pressed 状态继承的旧版边距、内边距和高度。

新增 30 组实际鼠标按下/松开检查，覆盖五个主工具、整页/适应宽度/手动缩放与 1280/1024 窗口，核对全过程 viewport 尺寸及变换（含缩放和位置）。修复前该组有 23 项失败，修复后全部通过。异步测试等待阶段排除外部桌面输入事件，直接发送的测试事件照常处理；最终 270 项完整回归全部通过。


## 2026-10-13：二级工具改为画布浮动面板

底部只预留主操作区：宽屏 88 逻辑像素，窄窗口两排主操作共 168 像素，比此前分别减少 80 像素。二级工具栏成为 viewport 内的普通子控件，居中悬浮在主工具上方，不参与主窗口布局，不使用会抓取外部第一下点击的 Qt Popup。

点击画笔或橡皮展开选项，再次点击当前工具切换显隐；移动/激光不显示空面板。未固定时，纸面鼠标、笔或触摸按下会隐藏面板，同一输入继续传给画布；图钉可固定展开。套索有选区时显示操作面板，取消选择后隐藏，拖动选区结束后重新显示。隐藏使用真实 hide，不留下透明命中区域。窗口改变大小时重新定位浮层，面板开关不触发页面适配。

新画布尺寸暴露了原触摸导航在无位置/倍率变化的数据包下仍重新约束视图而累积取整误差的问题，navigateTouch 对静止输入提前返回，保留有实际变化的平移/缩放路径。

283 项集成检查全部通过，覆盖 30 组主工具实际按下/松开、浮层布局、重复点击、固定与落笔自动收起、鼠标/触摸第一笔、隐藏命中、选区显隐及原有书写、触摸、图形编辑和 PDF 导出。实际希沃触摸体验仍以设备试用反馈为准。

## 2026-10-13：B · 纸感书房美术风格

采用用户选定的 B 方案：暖白工具面板、暖灰工作区、陶土色选中态与细边柔影。保留浮动二级栏和既有工具布局，按下状态不改变控件尺寸。主工具图标提供独立的选中、未选中和禁用配色；激光改为笔身、按钮与放射光点的原创 SVG。

统一菜单、下拉列表、插页/触摸设置弹窗、输入框、按钮、复选框、颜色窗口、滚动条、滑动条、缩略图面板和选区控制点的色系。笔迹颜色、PDF 纸张与导出内容保留原样；文件选择器及窗口标题栏沿用 Windows。

验证：283 项集成检查全部通过；真实 Qt 截图复核主工具、浮动面板、插页及图形下拉、控件材质和缩略图。画布外背景的像素预期同步为新主题暖灰。四个既有程序目录已同步更新；真实一体机美术效果仍待设备试用。

### 文件菜单遗留灰底修正

显式覆盖 QMenu::item 的背景和边框，以及分隔线的旧虚线边框，避免 OpenBoard.css 的逐项灰底继续生效。文件菜单与子菜单保留暖白面板、陶土色悬停及清晰行距。截图检查改为按 objectName 定位实际文件菜单，避免误抓工具栏溢出菜单；背景像素检查按设备像素比换算。
菜单修正验证：285 项集成检查通过，实际文件菜单与视图缩放子菜单截图已确认；四个运行目录同步更新。

## 2026-10-13：关闭卡顿与退出崩溃

发现两个退出生命周期问题：QCloseEvent 始终被忽略，在 Qt 6 的 quit 关闭顶层窗口路径中会拒绝退出并重复调用关闭；PDFBoard 的浮动界面事件过滤器又在控制器释放后仍访问 boardController，造成窗口销毁阶段的访问异常。隔离退出探针曾返回 0xC0000005。

修复：接受关闭事件并防止重复清理；退出时先销毁界面协调对象，移除事件过滤器、连接和排队回调，再销毁各控制器；关闭过程中事件过滤器不再操作画布。保留正常保存和后台写入等待，不靠强制终止退出。

验证：285 项功能回归通过；菜单退出、窗口关闭、完整编辑回归后关闭均返回 0。测试中的应用清理分别约 51、54、70 毫秒（非所有文档/设备的保证）。新增 log/shutdown-timing.log 记录每次最近退出的各阶段耗时，便于复查大文档或学校设备，不包含文档内容。

## 2026-10-13：缩略图操作与页面删除确认

缩略图仅显示带文字的“删除”“复制”两项，选中或悬停时显示，56×48 逻辑像素点击区。复制直接在当前页后插入完整副本并跳转，不经过剪贴板。最后一页的删除禁用。

修复生命周期风险：原删除回调捕获可能失效的缩略图 this，原复制直接在图形事件分发期间改动页面与缩略图。现在两项操作都延后到事件分发结束，以共享文档引用和页索引执行，并绑定缩略图场景的生命周期；不访问已销毁的缩略图。

删除使用无插画的暖白确认框，明确“删除页面 / 取消”，默认和 Esc 均为取消，说明原 PDF 不受影响。授课模式通用确认框也不再使用 OpenBoard 的旧位图插画。
验证：292 项集成检查通过，包括实际缩略图点击复制、批注保留、取消/确认删除和最后一页保护；编辑后正常退出返回 0。确认框与按钮真实截图已复核，四个程序目录同步更新。

## 2026-10-13：统一样式与仅手动保存

当前授课模式以本条为准：取消定时自动保存及退出恢复。文档工作目录改为每次运行独立的系统临时目录，用于翻页、复制、渲染和导出；正常退出后清理。只有左下角“文件 → 保存批注文件…”将带批注 PDF 写入用户指定目录。没有 Ctrl+S 或笔记格式的另一个保存入口。原 PDF 不覆盖；旧版本已有的笔记目录不删除。工具预设、最近文件列表仍保留。异常终止可能留下系统临时文件，但下次启动不会加载它们。

授课模式不再加载 OpenBoard 全局灰色样式；统一菜单、通用按钮、进度框、滑动条、提示条及窗口图标。隐藏的旧模块源码/许可保留，不作为课堂入口。缩略图展开时浮动选项栏避让侧栏，不改变画布尺寸或缩放。

验证：297 项完整回归通过、正常退出码 0；实际菜单保存 PDF、退出清理临时工作目录、再次启动空白页和已保存 PDF 保留均通过。触摸覆盖单指、双指误写回滚、平移/缩放锁定、大触点临时橡皮及恢复、取消/失焦、跨页和重复操作。实际 Qt 控件截图已检查。本轮没有新增真实触屏设备验收；此前设备可用，不代表这版实机验证完成。

## Preview 8 — conservative fountain settings (2026-10-15)

- No ordinary-pen rendering or interpolation changes. Fountain options latch per stroke and default to legacy geometry; frozen preview.7 contours are compared exactly for live/final solid/dashed paths.
- Optional bounded spatial smoothing protects endpoints and corners, leaving raw gesture/recognition samples unchanged. No prediction or backend replacement.
- Palm eraser toggle lives inside settings; persisted existing choice retained, restore defaults enables it with 20 px.
- Settings use themed touch-sized tabs. Regression covers configured fountain SVG and rendered PDF, pressure, undo/erase, and settings cancel/default behavior.
- True end-to-end latency and school hardware handwriting feel have not been measured in this change.
