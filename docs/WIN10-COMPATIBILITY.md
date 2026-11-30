# Windows 10 1607 兼容改造记录

## 状态（2026-11-07）

已复现原包在 14393.0 / 15063.0 的失败，并完成 Qt 6.9.1 官方兼容路径的窗口探针和原产品启动对照。采用同版 QtBase 重建，并为旧系统选择 Qt 内置字体/DPI 选项。**不降级 Qt、不修改 Qt 源码；干净提交74c3349的兼容试用包已构建，并完成两台旧系统四档课堂回归。** 逐包哈希和验收边界见 [交付记录](COMPAT-DELIVERY-74c3349.md)，不宣称完整目标矩阵或真实学校验收通过。

- 基线：`d95d2269a550cd1ab4af6e0bed24e0d32e6a7e77`；分支：`codex/win10-1607-compat`。
- 目标：一个完整便携包，Windows 10 1607（14393）起的 x64 系统与 Windows 11。目标不等于已验证支持。
- 不支持 Windows 7/8、32 位及 1607 以前的 Windows 10。
- 保持普通笔、触摸归属、保存确认、文档和更新清单格式；不改网站、COS、preview.14 通道，不推送、不发布、不生成新密钥。
- 原工作区未跟踪的 `.tools/`、环境检查脚本和数学题面 PDF 保留原样，不纳入本分支。

## 本机隔离目录（维护者本机示例）

- 工作区：`D:/PDFBoard/build-baseline/worktrees/win10-1607-compat`。
- 工具、镜像、虚拟磁盘和证据：`D:/PDFBoard/build-baseline/win10-compat/`，不加入 Git 或教师包。
- `baseline/preserved-artifacts.json`：现有 ZIP、授课 EXE 和公开候选运行库的 SHA256、长度和文件版本。
- `baseline/CheckSystem.original.cmd`：原未跟踪环境检查脚本的留存副本。其版本判断不是实际插件失败根因证据。
- 原依赖仓库提交：`85a0ce6cc7660ea5b439d936c8fe8667580cbbb2`。

公开许可材料候选清单为 1.0.0、Qt 6.9.1 msvc2022_64、源码 `4367da9157a5174ee08b15829dc64923d87f245a`，EXE SHA256 `BEEBA23F1A045BBE5FDCD3A0D3F6A21E3E9F815483EA7622FEC086E09E3D35B7`。本轮以实际文件哈希留存为准，不以历史日期推断产物。

## 方案选择门槛

1. 在真实旧 Windows 虚拟机运行完整原包，记录系统全版本、Qt 插件加载日志和原生加载错误。不能以宿主机静态依赖检查或版本判断代替。
2. 优先调查现有 Qt 的官方构建选项和上游修复；只有证据对应失败点时才试较早 Qt 6。
3. 若需要大量自研 Qt 补丁，评估 Qt 5.15 的可取得补丁版、接口迁移及依赖重建范围。
4. 完整改造前提交确定版本、来源、工具链、依赖组合及 1607/1703 探针结论。无可行证据则停在研究阶段。
5. 需要重写笔迹/输入算法、删功能或长期维护私有 Qt 兼容分支时另行讨论。

## 当前环境与来源

宿主为 Windows 11 Pro 10.0.26300、AMD Ryzen 7 9800X3D、约 48GB RAM。本机未找到已有旧系统镜像或虚拟机工具。用户已授权安装独立 QEMU 工具及重启这两台隔离测试 VM；不涉及宿主重启、启用系统组件或修改防护。

- QEMU 11.1.0 Windows 构建来自 [QEMU 官网指向的 Windows 构建站](https://qemu.weilnetz.de/w64/)，安装包 SHA512 与该站校验文件一致。解包运行，不改 PATH、不安装驱动。
- 1607 英文 x64 LTSB Evaluation 镜像从 [微软下载服务器](https://download.microsoft.com/download/1/B/F/1BFE5194-5951-452C-B62C-B2F667F9B86D/14393.0.160715-1616.RS1_RELEASE_CLIENTENTERPRISE_S_EVAL_X64FRE_EN-US.ISO) 下载，实际系统 `14393.0`；3577636864 字节，SHA256 `af9a46ddd2a88ea01e9d3a52f56cf48e6e9d989e5a35f6e88d68be48dccfcb8d`。
- 1703 英文 x64 Enterprise Evaluation 镜像来自 [微软下载服务器](https://download.microsoft.com/download/B/8/B/B8B452EC-DD2D-4A8F-A88C-D2180C177624/15063.0.170317-1834.RS2_RELEASE_CLIENTENTERPRISEEVAL_OEMRET_X64FRE_EN-US.ISO)，实际系统 `15063.0`；4246669312 字节，SHA256 `0327731203f0c8ac0dfb607b7cfc5a91ba9a76cdc9a9852a8345a8b267d34f83`。两份下载记录为 `baseline/image-*-hash.json`。
- 虚拟机仅使用新建虚拟磁盘和只读测试材料；禁用虚拟网卡，不挂载宿主私人目录、物理磁盘、凭据或讲义。
- Qt 官方支持边界参见 [Qt 6.9](https://doc.qt.io/archives/qt-6.9/supported-platforms.html)、[Qt 6.2](https://doc.qt.io/archives/qt-6.2/supported-platforms.html)。较早 Qt 6 不自动代表支持 1607。

WHPX 使用本机已有组件，未安装或启用系统功能。初始虚拟机在 Setup 重启时出现 `Unexpected VP exit code 4` 并暂停；已留存 stderr 和截图，改用 QEMU 的 `whpx,kernel-irqchip=off` 后两套系统完成启动。这是虚拟化环境问题，不计作 PDFBoard 失败。参考 [QEMU 已报告的同类重启问题](https://gitlab.com/qemu-project/qemu/-/issues/2042)。测试机没有网卡，Windows 内的本地回环探针不访问外网。

## 探针与证据范围

- `tools/compat-probe/`：不依赖 Qt 的原生加载/系统接口探针，以及最小 Qt 窗口、绘制、合成鼠标、回环 TCP 和 SSL 库加载探针。合成输入不等于真实触摸验收，SSL 库可加载不等于 HTTPS 验收。
- `baseline/imports-r2/inventory.json`：实际候选包 73 个二进制的静态需求，1642 个唯一命名系统接口；另列序号导入与非 x64 文件，不把它们算作已核对。动态查询仍需真实功能覆盖。
- `baseline/host-system-exports-r2.txt` 与 `baseline/qt-probe-offscreen-host.json`：宿主 Windows 11 的探针结果，仅用于验证测试工具及运行库；不代替旧系统，也不是本轮完整课堂回归。
- `vms/*/serial.log`：虚拟机内记录真实系统版本、原包和 EXE 哈希、原生加载返回值、Qt 插件日志。原包 ZIP SHA256 为 `AD81FF29F92CB20556A22DA8B572D02CA5930F41593BE4409A9F8517E6E32D84`；测试解压目录独立于宿主的教师包。
- `extract-guest-log.py` 将串口中的 Qt / 窗口 / 产品日志解码到新目录，不覆盖旧报告；`LastRunCompleted` 仅表示探针执行完成，不代表产品通过。

## 原包实际失败（2026-11-07）

| 系统 | 原生加载结果 | 系统接口证据 |
|---|---|---|
| `14393.0` | Qt6Core / Qt6Gui / qwindows / Qt6WebEngineCore 均返回 127；Poppler 可加载 | 缺少 `KERNEL32!SetThreadDescription` 与 `UIAutomationCore!UiaRaiseNotificationEvent` |
| `15063.0` | Qt6Core / Qt6Gui / Qt6WebEngineCore / Poppler 可加载；qwindows 返回 127 | `SetThreadDescription` 已存在；缺少 `UiaRaiseNotificationEvent` |

1703 的 Qt 插件日志明确显示 qwindows 已找到但不能加载，原因是 `The specified procedure could not be found`；随后出现与现场一致的 `no Qt platform plugin could be initialized`。证据为 `baseline/guest-1703-r2/qt-1.log`、`app-3.log` 和 `vms/1703-15063.0/baseline-result.png`。1607 证据为 `baseline/guest-1607-r1/`。第一版 PowerShell 启动记录部分退出码为空，不用空值判断成功；1703 探针停在报错弹窗被超时终止，产品也停在报错窗口，不能把 `APP_EXITED=False` 当作启动成功。下一轮探针改为直接持有 Process 句柄。

另外检测到旧 `libeay32.dll` 的 VC2013 依赖未随包提供（84 个 `msvcr120.dll` 接口缺失），此项与 qwindows 的接口错误分开记录；尚未证明该旧库被当前课堂路径加载，不以它解释 Qt 插件失败。包内还有非 x64 的旧 `ssleay32.dll`，未纳入 x64 接口计数。后续打包须核对实际依赖链，不能从已交付包直接删文件。

Qt 6.9.1 原始源码在 `qthread_win.cpp` 和 `qwindowsuiamainprovider.cpp` 中使用 `QT_WIN_SERVER_2016_COMPAT` 条件分支，将上述两个接口改为运行时查询，在缺少接口时保留兼容路径。已以 MSVC 19.44.35229、Windows SDK 10.0.26100、Release/shared、OpenGL dynamic、OpenSSL runtime 和 `/DQT_WIN_SERVER_2016_COMPAT` 独立构建 QtBase；**源码没有自研补丁**。构建成功及接口消失仍不足以证明完整包兼容，须继续做两套旧系统的窗口、网络和产品对照，继续验证完整课堂功能。官方支持表的 1809 边界不会因此被改写为官方支持 1607。

两套评估系统桌面均显示评估许可已过期，测试不规避激活或修改日期；结果限定为本次短时隔离复现，不作为长期授课或商业系统授权证据。

## 验收矩阵

| 系统 | 当前结果 |
|---|---|
| 1607 较早补丁 | 2016 LTSB Evaluation `14393.0`：原包加载失败，兼容 QtBase 的窗口、绘制、合成鼠标、回环网络和原产品启动通过；最终74c3349同提交测试实际100/125/150/200%各880项通过（各跳过2组），真实产品签名安装/正常关闭与四种启动专项通过 |
| 1607 后续补丁 / 2016 LTSB | 后续补丁状态未验证，不以 `14393.0` 代替 |
| 1703 | Enterprise Evaluation `15063.0`：原包 Qt 插件弹窗已复现，兼容 QtBase 的窗口、绘制、合成鼠标、回环网络和原产品启动通过；最终74c3349同提交测试实际100/125/150/200%各880项通过（各跳过2组），真实产品签名安装/正常关闭与四种启动专项通过 |
| 1809 / LTSC 2019 | 未验证 |
| 21H2 / LTSC 2021、22H2 | 未验证 |
| Windows 11 | 宿主 `26300.9711` 四档课堂各 880 项通过，2 组缺少私人样本跳过；不代表一体机输入或长期性能验收 |

每项需记录完整版本和包哈希。最低版本通过不推定后续版本通过；虚拟机通过不替代触摸、U 盘、连续授课或分发安全验收。加页失效作为单独问题，不归入启动故障。

## 已选组合与启动对照

采用 Qt 6.9.1 官方 QtBase 源码 + `QT_WIN_SERVER_2016_COMPAT`，保持其余 Qt 模块同为 6.9.1。来源为 Qt 官方 submodules 归档，SHA256 `40CAEDBF83CC9A1959610830563565889878BC95F115868BBF545D1914ACF28E`。MSVC 19.44.35229 / SDK 10.0.26100.0，Release/shared、OpenGL dynamic、OpenSSL runtime、Vulkan 和 Zstandard 启用，无 Qt 源码补丁。该宏是上游源码条件分支，不扩大 Qt 官方支持声明。

- Zstandard 1.5.7：官方源码 SHA256 `37D7284556B20954E56E1CA85B80226768902E2EDABD3B649E9E72C0C9012EE3`，静态链接；程序、测试、contrib 和多线程关闭。
- Vulkan-Headers 1.3.296：官方源码 SHA256 `E204E0B3C19F622D197DF945737F5DB913D6621830999B8578D34E80A7C90585`，仅编译头文件。
- OpenSSL 编译头文件 3.0.15；实际随包动态库 3.5.4。Poppler 23.01.0；QuaZip 从既有第三方仓库固定提交独立重建。其他运行库先保留原候选内容，不从未知目录补 DLL。
- SDK 在独立目录复制原 SDK 后覆盖本轮 QtBase 产物，保持编译工具、头文件与 QtBase 库一致；实际测试运行库来自原候选副本覆盖同一 QtBase 产物。二者不借开发机 PATH 补依赖。

第一次 QtBase 实验缺少 Zstandard：小窗口通过，但原产品因 QtWebChannel 所需 `qResourceFeatureZstd` 导出缺失无法启动。该失败保留，不能用小探针代替完整产品。补齐后 `baseline/qtbase-full-export-gaps.json` 未发现原候选命名导入与新 QtBase 的导出缺口；动态依赖仍需功能测试。

最终启动对照：`baseline/guest-1607-compat-full-r1`、`baseline/guest-1703-compat-full-r1`。两系统均通过 QtCore/Gui/qwindows/WebEngineCore/Poppler 原生加载、Qt 平台初始化、小窗口绘制/合成点击/本地 TCP/SSL 库加载；原候选 EXE 覆盖新运行库后进入课堂。截图里的英文系统中文方框仍需查清字体条件，不能记中文显示通过。1703 残留此前原包失败的错误报告窗口，须与本轮进程区别。

构建日志：`build/qtbase691-compat-full-build.log`、`build/profile-qt691-compat-build.log`。编译通过只代表当前源代码可构建；正式试用包必须来自最终审查后的干净提交。

## 中途独立审查与脚本验证

固定比较 `d95d226...94c7b47`，分别审查项目规范与实施规格。共同发现测试报告源码身份可能错配、QuaZip 原地构建未受配置隔离；另发现打包目的地可能包含源目录，以及兼容标签未绑定依赖记录。已局部修正，第二次静态复核无新增阻断项；仍需实际构建与拒绝路径测试。

配置验证在 PowerShell 5.1 和 7 各通过 10 项；离线发布规则 8 项通过（首次受限临时目录权限报错，改用明确隔离目录后重跑通过，不计产品故障）。证据 `baseline/profile-tests/*/results.json`、`baseline/release-policy-tests.txt`。

`baseline/updates-94c7b47/`：使用实际新运行库副本，系统 PATH 隔离，中文/空格路径下，更新核心签名与事务、下载恢复模拟、启动事务测试及真实更新器拒绝/回退检查退出均为 0。没有写入或访问生产更新通道；不等同于新签名完整升级包的全流程验收。

以下为早先检查点：当时虚拟机完整输入回归等待重启确认；后来用户已授权重启，完整回归已继续，不能再把本段当当前阻塞。

## 2026-11-07 早期检查点（历史，已被后续记录替代）

- 产品/测试构建提交：`2d5d11dee134f8bbc1e25d396c620632d9e3fcc0`，构建和打包时源树干净；无 `src/` 业务代码差异。
- 验证目录：`build-baseline/win10-compat/stages/compat-2d5d11d-validation`（相对原 D:/PDFBoard）。这是内部验证包，尚不交给老师。
- 测试只读 ISO 与包记录：`experiments/classroom-2d5d11d/classroom.iso`、`validation-package.json`。ZIP SHA256 `2b8c07de2c6910f7261c924df900186dbb1036aa63a9546a0e6087015c480c6d`；EXE SHA256 `9A2D4429D22B7363714C7E3299B7CB8475F4D6CD5989C2FCC74114429B0198CA`，构建目录、验证目录和 ZIP 内三方一致。
- 宿主 `26300.9711`：新诊断器在 PowerShell 5.1 运行，关键文件校验与平台插件初始化成功；离线更新核心、下载恢复模拟、启动事务及真实更新器边界/回退测试通过。证据 `baseline/diagnostic-host-2d5d11d.txt`、`baseline/updates-2d5d11d/`。没有运行真实签名新包升级流程，不将模拟网络检查称为实际 HTTPS 下载验收。
- 审查修复的确定性验证：旧源码测试 EXE 与另一提交候选的组合被拒绝；嵌套打包目的地被拒绝且目录未创建；实际应用 Makefile 仅链接本配置的 `products/quazip/quazip.lib`。四项通过，见 `baseline/review-guard-tests/results.json`。双轴静态复核未见新增阻断项。
- 原包留存的 103 个文件重新核对 SHA256，全部不变：`baseline/preserved-recheck.json`。
- 尚未开始本轮完整课堂回归：两台旧 VM 保留原失败的弹窗，重启请求被自动审批要求单独确认，用户答复待收。不得以该阶段记录宣称已完成兼容改造。未进行宿主前台手势测试，也未取得本轮暂停桌面操作的确认。
- 下一步：确认后仅重启测试 VM；通过 QMP 挂载上述只读 ISO，运行 `e:/probe.ps1` 的单档回归及 `-Startup` 专项。宿主前台四档测试另协调暂停操作。核对英文旧系统中文方框的字体环境，独立验证两种加页与取消、保存、触摸、缩放和截图。其他 Win10 补丁版本、真实 USB、一体机手感及连续授课仍未验收。
- 本轮没有推送 Git、创建 Release、修改网站、COS、preview.14 通道或发布密钥。QEMU 独立工具已安装；没有启用系统组件或修改防护。两台隔离 VM 仍在运行，不自动重启或更改其状态。


## 字体、DPI 与完整课堂测试（2026-11-07 后续）

旧系统安装了微软雅黑/宋体，但默认 DirectWrite 字体数据库在 14393 上没有列出字体，最初只检查非零 glyph 编号未能发现方框。Qt 6.9.1 的 `qwindowsdirectwritefontdatabase.cpp` 对 IDWriteFactory6 查询失败后直接返回；官方 GDI 后端在 14393 / 15063 分别列出 97 / 98 个字体族，并正确解析 Microsoft YaHei UI。现探针同时检查字体族、解析字体及截图，不将文字方框归为“系统没有中文字体”。

14393 的系统缩放为 150%，默认 per-monitor v2 初始化失败，导致 DPR 为 1 而屏幕逻辑尺寸为 1280×800，输入坐标与 viewport 不一致。指定 Qt 自带 `dpiawareness=2` 后 DPR 为 1.5，原笔迹边缘裁切、图形规整与保存重开失败消失。15063 不需要该覆盖。平台参数以冒号分隔；早期 `classroom-gdi-dpi-r1` 使用逗号的实验无效，不用于证明 DPI 前后差异。

应用及诊断器共用 `UBWindowsPlatform.h`，在 QApplication 创建前选择选项。14393≤build<17763 默认 GDI；仅 build<15063 加 per-monitor v1。现代系统、非 Windows 平台、显式字体/DPI 选项和平台候选列表保持原样。此路径不改输入算法、笔迹、PDF 保存或用户配置。

本轮中间测试 EXE `64EFD943ADD0C82CA042B6F200899BB43592E1DD5ED963EF6892F6CD05468276`，实际运行库 ZIP `606AB06A28ACDF87DB047F11DBA73CED07725F5113E812AEFBC4483133F7D458`，来自 b957425c 上的明确脏源码快照，不作为最终干净交付身份。

- `baseline/guest-1703-native-tests-r1`：15063.0，实际 DPR=1.5、逻辑1280×800，880项通过、退出0、SessionRemoved=true。设置400×300和长更新内容截图已复核，中文正确、底部按钮可见。
- `baseline/matrix-native-r1/1607-14393.0-dpi150`：14393.0 同一实际缩放、880项通过，退出0并清理。
- 工作区 `build-baseline/hardening-runs/compat-final-platform/`：26300.9711，Scale 1/1.25/1.5/2 各880项通过，分别为 `20261107T103122809-db03dabc878f41e6a9da1076520f1c91`、`20261107T103228159-3bf7a2baadc743118e33e36ff6c438a7`、`20261107T103333976-da3b4d93c9c94c8cb0f8b560e02ec3e1`、`20261107T103439499-d944c0853e8d41ba98cdba1a2c16e31d`。各跳过2组缺失的私人CJK样本，退出0、会话清理。200%课堂截图已复核。

### 失败证据与测试调整

`baseline/guest-1607-native-wer-r1/failure.dmp` 保留旧失败的真实转储；`stack-with-images.txt` 使用对应 DLL 解码，位于 QAbstractScrollArea::viewport；公共对象地址映射与源码对应到 scheduleContinuousPageUpdate。测试原先断言失败直接退出事件循环，绕过课堂 close；主窗口销毁后 Persistence 析构中的 processEvents 仍可触发排队回调。新测试无论成功或断言失败都走正常 close，析构后保留失败码，不修改产品析构算法。

`baseline/guest-1607-normal-close-negative-r1`：881项中仅明确注入的末尾失败，报告passed=false，进程退出2；关闭日志包含 board closing complete、main window deleted、persistence destroyed，SessionRemoved=true。验证的是失败报告与正常收尾，不计成881项课堂全绿；不宣称其他产品生命周期风险因此全部消除。诊断 WER 仅临时配置隔离VM，未修改宿主。

原生空 QDialog 同样出现重复 resize 客户区少6物理像素，产品与原生对照一致。150%时为4逻辑像素；100%时为6，旧固定4逻辑像素的测试在 `baseline/matrix-native-r1/1703-15063.0-dpi100` 报3项失败，其余通过且正常退出2。125%追加复现原生resize响应交替相位与产品不同，但双方宽差只有0或5。最终固定规则：仅14393/15063允许产品宽差属于本轮原生两遍序列实测集合，双方高度精确、宽差≤ceil(6/DPR)，其他系统仍严格等于请求尺寸，保留内容不改变 settled size、按钮44px/可达、滚动和触摸隔离的全部断言。该修订的各档复验另行记录，不能把修改前红报告算成通过。

### 本轮完成与待现场验收

最终审查、干净提交重建、实际安装/启动/退出及哈希链已完成。最终证据在 `baseline/final-74c3349-r4/`；各旧系统四档880项全部通过、各跳过2组，进程退出0、SessionRemoved=true。`baseline/diagnostic-vms-final/` 确认随包诊断在两台旧系统的非提升权限进程中通过。200%早先240秒超时及评估VM自动关机中断保留；延长到600秒后同一二进制280.28秒完整通过，最终清洁构建复验也通过。详细失败链与修正见交付记录。

待验收：其他系统版本和补丁状态、真实一体机、U盘、长期授课与分发安全验收，以及同机同文档的手写/翻页性能对照、真实HTTPS下载链路。现有两台评估VM的短时结果不推定所有1607以上版本通过；仍不推送、不更新任何线上源或重签发布密钥。

缩放矩阵采用 Windows 原生150%乘以 Qt 进程倍率，探针记录有效DPR为100/125/150/200%；不冒充已分别调整Windows原生缩放设置或跨屏切换测试。
