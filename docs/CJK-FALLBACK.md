# 中文 PDF 兜底字体验证

初始范围：独立本地试用包。随后获用户授权上传原包、更新网站下载并推送分支，详见 [部署记录](WEBSITE-DEPLOYMENT.md)；preview.14更新源不变。产品基线03150cb（产品74c3349）。教师原始故障PDF尚未取得，本次是可复现的缺字体防护，不宣称已定位该文件的根因。

## 实现

- 沿用Qt6.9.1与Poppler23.01.0；`XPDFRenderer`初始化Poppler后配置随包字体。
- Poppler先使用嵌入字体，之后现有外部字体/系统匹配；只为缺失的SimSun、MingLiU、ArialUnicode默认映射添加兜底。GB1/CNS1使用宋体风格，未知CID集合默认使用黑体风格。
- 不把字体安装到Windows，不改变Qt界面字体或PDF原文，不承诺楷体/仿宋等外观相同。
- 字体来源和派生步骤：`resources/cjk-fonts/SOURCE.md`。静态400字重、保留原SC字符集、无字符裁剪。普通保存仍保留原PDF；不主动向源文档嵌入替代字体，因此其他没有相应字体的阅读器仍可能缺字。
- 字体审计测试新增实际字体来源记录；`--shutdown-after-tests`沿正式控制器关闭，避免仅退出事件循环导致测试资源未正常收尾。

## 验证方式

`tests/pdf-font-audit/make-cjk-fixtures.py`生成GB1简体、CNS1繁体、未知Identity-H+ToUnicode以及两份嵌入字体对照。隔离测试包分别暂存/恢复兜底字体；不删除宿主系统字体。比较图像及实际选择文件，确认负对照缺字、正对照恢复。使用实际`XPDFRenderer`及`UBExportFullPDF`检查渲染、批注保存与重开。测试目录以lasso-test-data结尾。

## 最终本地交付（2026-11-17）

- 产品提交：`ef8882fa0654c999ea55d4153a47e4b09e4d66d9`，干净工作区构建；后续文档提交不冒充产品来源。
- 包：`releases/PDFBoard-1.0-cjk-trial1.zip`，267,203,469字节。内部版本仍为1.0.0候选，此文件名仅标识本地字体试用，不作为更新通道版本。
- ZIP SHA256：`4f508f076a102e6361098822060f9c98fb0faae91d62d52eddbc17d277f269b1`。
- EXE SHA256：`64f3d0f4f8af8f0701c3da827ec0f781a17b945e2f6951fe831001acc1a527e5`。
- 同源码测试EXE SHA256：`5865942d85d62bc137f2bbdf70802a6bfd41845a1337b536def7fbf01e340e25`。
- 对应源码：`releases/PDFBoard-cjk-source-ef8882f.zip`，SHA256 `22aa1327d049c9eb0e338a65732cb2043886ed9fe437314c2091a424c0823481`。
- 校验文本：`releases/PDFBoard-cjk-trial1-SHA256.txt`。本机前缀均为仓库根目录，非公开下载地址。

## 本轮验证结果

| 检查 | 结果及限制 |
|---|---|
| Windows 10 1607，14393.0，最终ZIP | 缺失所需替代字体的CNS1及Identity-H样本：无随包字体时中文为空，恢复随包字体后正常。记录实际使用PDFBoardCJKSerif / PDFBoardCJKSans文件并复核截图。 |
| 1607现有字体优先级 | 系统有SimSun、微软雅黑和mingliub扩展字体，**不是所有中文系统字体均被删除**；GB1仍使用系统SimSun，像素不变。缺的是相应CNS1/通用CID匹配。 |
| 1607嵌入字体 | 两份嵌入宋体/黑体风格样本在有无随包字体时逐像素一致，仍报告为embedded。 |
| 批注保存与重开 | 5份样本导出均成功、无警告、无栅格化回退；重开后排除新增蓝线及其3像素抗锯齿边缘，所有其他像素一致。四个测试进程均退出0。 |
| 真实产品窗口 | 最终ZIP里的产品EXE打开缺字体样本，中文、繁体和标点可见；截图人工复核。保存确认选择不保存后正常退出0。 |
| 本机Windows 11，build26300 | 最终测试EXE和实际包运行库重跑MathVault 20份/65页；与改造前65张图逐像素一致，正常退出0。原讲义只读，私人路径和样本不进Git/交付包。 |
| 包完整性 | ZIP CRC、EXE/字体SHA256及版权许可文件通过；3340文件，最长内部路径114，短路径预算通过。 |
| 发布规则 | 8项离线release-policy测试通过。未运行任何上传、更新源发布或Git推送。 |

独立证据根：`build-baseline/cjk-fallback-20261117/`（本机忽略目录）。最终证据为 `vm1607-final/summary.txt`、`verification.json`、`comparison.png`、`product.png`，`mathvault-final/comparison-prior.json`、`process.json`，`archive-verification.json`、`delivery.json` 及 `build-final/*-build.json`。运行脚本和准备材料同目录保存。早期无效CNS编码/字符样本、被打包检查拒绝的准备目录、解压空间不足记录均保留，不计为通过；最终重跑已通过。

未验证：老师原始故障文件、真实一体机/USB运行、特殊或损坏编码、所有生僻字、原字体外观完全一致。1703及其余Windows版本本轮未重跑字体专项，不借用上轮兼容测试冒充本轮结果。保存不会自动给PDF补嵌入字体，其他阅读器仍可能需要相应字体。首次下载安全提示仍按实际分发环境验收。

线上旧ZIP `PDFBoard-1.0-trial-r2.zip` 本地归档SHA256仍为 `3f2b7c5e24c90d99b8e5991636b547c039652639f7c1a5c5e2769675ca1f2838`。旧包未覆盖；本轮没有网站/COS/preview.14更新源写入，也没有推送Git。

## 后续上线（2026-11-17）

用户在本地交付后授权上线。上述测试包未重打、对应源码仍为ef8882f；原样上传新COS前缀并全量HTTPS回读核对，网站下载已切换，分支已推送。前文“未上传/未推送”描述的是本地交付时点。具体路径、校验及回退见部署记录。
