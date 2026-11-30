# 教师 ZIP 长路径修复交付（2026-11-07）

用户反馈 Windows 自带解压报 `0x80010135：路径太长`。独立分支 `codex/portable-short-paths` 修复打包路径，不要求老师改系统设置或安装解压软件。此处记录本机与隔离系统证据，公开部署结果见 [部署记录](WEBSITE-DEPLOYMENT.md)。

## 产物与身份

- 新包：`releases/PDFBoard-1.0-trial-r2.zip`，252309321字节、3331文件，顶层 `PDFBoard/`。
- ZIP SHA256：`3F2B7C5E24C90D99B8E5991636B547C039652639F7C1A5C5E2769675CA1F2838`。
- 产品提交：`74c334943266729362d4d69dbe7fad34c15fabbe`；程序未重编，版本/更新序号仍1.0.0/17。
- EXE SHA256：`48CCA3A909639D2F6ABE0267FDC54DC979A97DC0737A75B4EA738C682BD0CC2F`。
- 打包提交：`f79cd7afb593c35d7c97afcfa6562a872a3a74eb`，干净状态生成；包内 `PackageRevision=shortpaths-r2`。
- 原包SHA256：`3AAA49A186AFA662AFDCE7EEB985FD2DEFB81E797C2317A309E5A13F33153FC6`，原包未覆盖。
- 程序源码包仍为 `PDFBoard-win10-1607-compat-74c3349-source.zip`；打包补充源码 `PDFBoard-1.0-r2-packaging.zip` 来自f79cd7a，SHA256 `EBA735684BF4A4CFD9595F488EA7DE00E7E4D7E7001E3956C9FE136A7F869CD9`，50107字节。

## 内容与检查

最长ZIP内部路径从187缩至114个UTF-16单位。只缩短许可目录/长文件名，`licenses/PATHS.json`提供原名、新名与哈希；catalog只调整文件引用，不改变SPDX身份。现有3328文件中3324原文逐字节一致；4项变化为构建记录、两份声明中的路径、catalog索引。83个EXE/DLL和程序资源/配置保持一致。新增路径索引、说明及1份恢复的许可文本。

旧SDK参考目录存在ICU/icu大小写碰撞，两份不同正文在Windows上被覆盖为一份。本次从catalog指定哈希对应的原始SDK SBOM中找回缺失原文，并以独立短名保存；169条许可正文引用全部校验通过。来源证据见 `resources/runtime-licenses/path-recovery/SOURCE.md`。这不代表此前暂缓的完整运行库来源审计已经完成。

路径检查5项、网站下载状态3项、离线发布规则8项通过。`VerifyPortable.ps1`检查84项、0不一致。一次路径测试受受限进程临时目录权限影响失败，使用项目独立临时目录重跑通过。首次重打因旧catalog大小写引用暴露而中止，修复并提交后重新从原包生成；失败暂存目录留作证据，未发布。

## Windows 自带解压验证

采用隔离虚拟机内的 `Shell.Application` 压缩文件夹组件（Windows自带），非Python或第三方解压器。测试ZIP与交付ZIP相同，逐次比较全部文件SHA256；无网络、无私人共享资料，不修改系统长路径设置。

| 系统 | 桌面 | Downloads | 中文及空格较深目录 | 实际程序 |
|---|---|---|---|---|
| Win10 1607 / 14393.0 x64 | 3331文件一致，最长205 | 3331文件一致，最长207 | 3331文件一致，最长244 | 启动、保存确认关闭、退出0、会话清理通过 |
| Win10 1703 / 15063.0 x64 | 3331文件一致，最长205 | 3331文件一致，最长207 | 3331文件一致，最长244 | 启动、保存确认关闭、退出0、会话清理通过 |

长度为包含解压目标目录的完整路径UTF-16单位数。路径预算不保证任意深度目录。没有在本轮重复普通笔/保存算法的全套课堂回归；程序与受测兼容包二进制一致。真实U盘、下载后Windows安全提示、学校设备仍按现场实测验收，不能把虚拟机硬盘当成U盘。

## 证据与复现

原工作区 `build-baseline/portable-shortpaths-r2/`：`package-audit.json`、`extraction-1607-14393.0.json`、`extraction-1703-15063.0.json`、`prepare_probe.py`、`probe.ps1`、`expected.json`。独立ISO只含交付包、哈希表和测试脚本；脚本仅允许专用 `PB-COMPAT-*` 虚拟机，数据目录以 `lasso-test-data` 结尾。Base64串口报告保存中文完整路径，普通串口文本的问号是ASCII日志显示限制。

新生成包执行 `python -I -S scripts/portable_paths.py check <ZIP>`；原包+指定SHA通过 `repackage` 可重新生成独立包。正式发布前仍遵守版本、签名与授权规则；本次只更换网站候选下载，不修改14自动更新源。
