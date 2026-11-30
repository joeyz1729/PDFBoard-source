# 运行库许可材料核对

2026-10-23。核对对象为 `releases/PDFBoard-1.0.0-candidate-final2`，产品源码 `70dcb32`。本轮整理资料并生成独立许可材料候选，不替换 DLL，不改已交付包，不执行发布。

## 这项工作是什么

便携包除了 PDFBoard，还带有别的项目开发的界面、PDF、图片、压缩和网络库。分发时，需要按各自许可保留版权声明、许可原文，以及适用的源码获取和修改说明。根目录的一份 GPL 文件不能代替所有组件的材料。

这不是要求老师安装开发工具，也不是已经发现运行故障。材料齐全与课堂功能验收是两件事。

## 首轮清点记录（后续进展见下节）

实际扫描 74 个 EXE/DLL（包括插件与离线 VC 安装器），发现 13 个现有许可/来源文件。这里的数量只是文件清点，不代表 74 个独立项目，也不代表 13 项均已完整审核。

| 组件 | 已取得的证据/材料 | 仍需完成 |
|---|---|---|
| OpenBoard / PDFBoard | 包中 LICENSE、COPYRIGHT；当前产品提交明确 | 发布时提供对应产品源码及构建材料；当前未推送，不声称公共仓库已对应候选 |
| Qt 6.9.1 与 QtWebEngine | DLL 版本资源均为6.9.1；已收集该版本 LGPL/GPL/例外文本 | 实际 DLL 与本机 SDK 哈希不同；不能把 SDK SBOM 当成本包的完整清单。追溯原运行库构建，补该构建包含的 Qt 第三方与 Chromium credits、源码/构建信息 |
| Poppler 23.01.0 | DLL 与同级第三方仓库 bin 完全相同；头文件及 vcpkg 元数据对应23.01.0；已提取其 GPL 原文 | 补足源码包、vcpkg port/patch 与构建信息的对应关系；不能用 poppler-data 许可替代 |
| OpenSSL | 实际版本：libcrypto-3-x64=3.5.4，libssl-3-x64=3.0.15，libeay32=1.0.2t，ssleay32版本字段仅1.0.2；已取3.5.4、3.0.15、1.0.2t许可 | 继续核实旧 ssleay32 的精确修订和构建来源；不因这次材料检查自行替换库，也不把不同版本标记直接判为运行故障 |
| ICU、FreeType、JPEG、XZ、TIFF、zlib、zstd | 版本来自实际 DLL 的文件/产品版本字段；按相应上游版本取得原文 | 核对完整版权范围和构建来源，再进入最终包；版本字符串本身不证明源码完全一致 |
| HarfBuzz、libpng、OpenJPEG、PCRE2、bzip2 | DLL内有可识别版本字符串；记录原字符串，按对应版本收集原文 | 结合构建记录完成来源确认；不把二进制中任意数字串当版本 |
| Brotli、double-conversion | 已记录 DLL 哈希；Brotli 与第三方仓库 bin 相同 | 现有目录未带对应许可和完整版本信息；需追溯所用构建后补原文，不套用最新版冒充 |
| QuaZip / minizip（静态链接） | 本地源码声明 LGPL2.1或更新及minizip许可；已收集标准原文与本地版权段 | 随对应源码保留本地改动与构建方式；不能只检查 DLL 而遗漏静态组件 |
| Microsoft VC++ | DLL版本14.44.35211.0，本机有Redist清单 | 核对本地分发文件与适用的Build Tools许可/Redist允许项；不能把整个Visual Studio第三方声明直接当作这些DLL的许可 |
| 字体、图标、编码数据、随包widget脚本 | 现有文件保留 | 文件存在不等于逐项覆盖；最终材料核对仍需包含这些资源 |

## 第二轮材料与当前边界

- Poppler源码压缩包SHA512与vcpkg port一致，六个port/补丁文件哈希与本地构建元数据一致，纳入独立源码材料包。
- Brotli导出版本为1.1.0；ssleay32内含OpenSSL 1.0.2版本串，分别保留原文。
- Qt 6.9.1 SDK参考目录包含489条组件记录、169份许可文本，包括Chromium相关文本。它不是当前运行库SBOM。实际库导出Chromium版本130.0.6723.192、安全补丁136.0.7103.114。
- 10个VC++ DLL与本机Microsoft.VC143.CRT分发目录哈希一致、签名有效；stage核验离线安装器签名。保留微软原始条款和阅读文本。
- 经用户授权安装Community 2022基础编辑器；安装成功，没有C++工作负载，原Build Tools保留。此记录不推断历史授权。
- 静态QuaZip/minizip源码另存；随包脚本保留原文并汇总613个版权/许可注释块。注释汇总不等于所有资源权利已独立确认。
- `resources/runtime-licenses` 接入stage，新包根目录提供第三方索引与源码说明。旧包不变。

仍需取得实际Qt运行库原始构建配置、补丁及完整第三方源码集合，并确认double-conversion精确修订。公开源码下载入口在用户授权发布时落实。因此STATUS中的CompleteLicenseAudit和PublicReleaseApproved仍为false，不把收集文本视为审核全部通过。不自行替换Qt来绕过来源确认。

## 证据和复核

证据根目录 `build-baseline/runtime-license-audit-20261023/`：inventory、msvc-binary-check、source-archives/poppler-source、poppler-port/retrieval、原始下载记录与最终delivery.json。含本机路径的报告不随包公开。

采集工具为 `scripts/audit-runtime-materials.ps1`、`scripts/collect-runtime-license-texts.py`、`scripts/build-qt-notice-catalog.py`；输出必须使用新目录，保留失败记录。分发材料来源及哈希见 `resources/runtime-licenses/sources.json`。

官方依据：[Qt许可](https://doc.qt.io/archives/qt-6.9/qtwebengine-licensing.html)、[Community条款](https://visualstudio.microsoft.com/license-terms/vs2022-ga-community/)、[微软可分发清单](https://learn.microsoft.com/en-us/visualstudio/releases/2022/redistribution)。完整对应源码是否齐备须按实际构建确认。

后续追查：QtWebEngine补丁指纹已匹配公开vcpkg 6.9.1#0/#1配方；完整配置仍待上游确认。double-conversion五个历史版本的许可文本相同，精确版本不足不单独等于许可违规。详见[来源追查与上游询问草稿](RUNTIME-PROVENANCE-FOLLOWUP.md)。本轮未改包、未发送询问、未推送或更新COS。

源码材料继续补充：已取得并双哈希核对三个主要Qt模块原始源码，另附匹配的公开补丁配方，放入独立证据补充包；仍不等同于全量运行库源码确认，具体结果见[后续追查](RUNTIME-PROVENANCE-FOLLOWUP.md)。
