# PDF 字体抽样回归（2026-10-12）

599 份库存，固定随机种子 20261012，按文字数量筛选、SHA256 去重，抽取 30 份文件。参考检查发现一份混合 OCR 样本后，用种子 20261013 随机补选替代。最终 30 份文字 PDF、75 页的抽查可见文本模式为 0 或 2，不含隐藏 OCR 模式 3。U 盘原文件未修改。

独立测试入口 PdfFontAudit.h 调用正式 XPDFRenderer，仅在隔离集成测试程序中、环境变量 PDFBOARD_FONT_AUDIT 指向清单时运行，不进入正式应用。清单记录原路径、SHA256、文件页数、抽查页码。参考使用 pypdfium2 / PDFium，与软件 Poppler 渲染不同。

29,906 个字符区域检查，8 处候选经放大视觉核对排除，都是细笔画、下划线或向量箭头的抗锯齿差异。人工另看过每份文件至少一页全页预览。未发现新增缺字；不代表全库全页保证，也不构成逐字语义校验。

报告 D:/PDFBoard/tmp/usb-font-audit/report.html。同目录保存清单、app-results.json、reference.json、comparison.json、字体信息及对照图。样本及输出均在仓库外，不提交教学 PDF。

辅助脚本位于 tests/pdf-font-audit，目前固定本机路径。将 E 盘 PDF 清单存到 D:/PDFBoard/tmp/usb-pdf-inventory.json，运行 select_samples.py；必要时 replace_ocr_sample.py 替换混合 OCR 文件；运行 render_reference.py。构建 PDFBoardTests 并复制至 lasso-test-runtime，设置 PDFBOARD_FONT_AUDIT=D:/PDFBoard/tmp/usb-font-audit/selection.json 后启动该隔离程序；最后 compare_renders.py 生成可疑区域。需要 bundled Python 的 pypdfium2、pypdf、Pillow、numpy。候选必须视觉核验。

正式应用未修改。使用已发布中文映射修复的相同源码及 resources/poppler-data；未嵌入字体在其他设备上的替代仍需实测。

## 导出专项补充与纠正

之前两份女子奥赛讲义的导出成功依赖图片回退，不能视为保留原 PDF 文字。旧布尔返回值不足以识别这种情况，现已增加 usedRasterFallback 等结果状态，集成测试明确要求不回退。

30 份抽样源中 8 份不能被旧合并器解析（xref 或内部解析错误）。使用现有 Poppler 对临时副本执行 writeForceRewrite，整理索引与对象结构后可直接合并，不栅格化，不改源文件。

修复后 30 份样本的 75 页全部真实加批注并调用 UBExportFullPDF 导出，均无警告、无图片回退。PDFium 独立读取导出文件，全部页面文字字符计数保留、纸张尺寸一致、蓝色测试批注存在。原两份完整讲义 10+49 页亦检查文字字符零丢失；186 项完整回归再次通过。抽查输出图确认中文、公式、图形及批注可见。

批量导出复现：在字体测试清单环境变量之外设置 PDFBOARD_EXPORT_AUDIT=1，再运行隔离测试程序；结果为 export-results.json。tests/pdf-font-audit/verify_exports.py 独立核验文本、页尺寸和批注。PDFBOARD_MERGE_PROBE=1 为解析诊断，不与导出模式同时设置。测试中遇到回退弹窗会自动关闭并记录警告，不算通过。

正式导出同时改为临时文件完成后再校验并原子替换目标，取消原来的先删除目标文件；失败返回 false，不再无条件返回成功。

导出图像另与原 PDF 的 PDFium 渲染进行逐字符区域对照：75 页、29,961 个区域，0 缺字候选；结果 export-visual-comparison.json。四个原运行目录已同步新二进制，SHA256 2401F498006072AE19CB571AF32BE94E67E1FC24A6BF2678C650248A62FE1F12。
