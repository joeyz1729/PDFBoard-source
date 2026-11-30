# 运行库许可与版权资料

本目录供随候选包离线阅读，保留原有项目和资源声明。当前材料状态见 `STATUS.json`。收集许可原文不等于已经验证所有上游二进制的完整构建来源。

`sources.json` 记录原文来源和SHA256，包含按实际版本收集的许可、Poppler与QuaZip/minizip版权段、微软原始许可文档和Qt来源参考目录。微软TXT为原始DOCX的段落文本导出，原DOCX一并保留。

`qt-source-reference/catalog.json` 和 `texts/` 包含Qt 6.9.1 SDK的489条组件记录及169份许可文本，其中包含Chromium相关原文。它是来源参考目录，**不是当前便携包的二进制SBOM**；当前Qt DLL与该SDK不同，原始构建选项和补丁仍需向运行库上游确认。未确认double-conversion的精确版本，其许可目录明确标为reference。

`bundled-script-notices.json` 汇总随包网页脚本中的613个版权/许可注释块及文件哈希；原脚本与各widget原有LICENSE均保留。注释提取不是对所有资源权利的独立证明。

最终采用哪些许可选项、所需版权/例外、源码及构建材料，应按实际包含的代码逐项确认。本目录保留上游给出的许可选项，不表示PDFBoard同时选择所有选项。

This software is based in part on the work of the Independent JPEG Group.

原文目录中的相对链接沿用上游，不代表对应源码已全部放入本目录。完整上游路径见 `sources.json`，源码与构建材料见包根目录 `SOURCE-REFERENCES.md`。发布前必须关闭STATUS中的来源待确认项，不能把本目录存在当成发布检查通过。
