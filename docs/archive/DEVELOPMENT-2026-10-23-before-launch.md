> 历史快照：2026-10-23 上线材料整理前。下文是当时记录，不是当前指令；相对链接已适配归档位置。

# 开发与换机接手指南

## 1.0前修订验证（2026-10-23）

`scripts/run-hardening-tests.ps1` 现在要求显式指定 `-RuntimeSource <候选便携目录>`，目录须含build-manifest.json及实际运行库；不再隐式复用旧测试目录。示例：

```powershell
pwsh -NoProfile -File scripts/run-hardening-tests.ps1 -RuntimeSource releases/readiness-validation-source -Run readiness-final -Scale 1
pwsh -NoProfile -File scripts/run-hardening-tests.ps1 -RuntimeSource releases/readiness-validation-source -Run startup-final -TempRootFailure
pwsh -NoProfile -File tests/Test-HardeningRunner.ps1
powershell.exe -NoProfile -File tests/Test-HardeningRunner.ps1
```

证据在 `build-baseline/hardening-runs/<Run>/<UTC时间-随机ID>/scale-<Scale>`，每次重新复制运行库，报告及配置不复用。`runtime-libraries.json`核对源包与运行副本DLL一致；`process-result.json`记录源码状态、EXE哈希、退出码、起止时间与报告位置。配置按App节写入后回读确认。新目录与报告时间校验共同防止读取旧绿报告；进程异常、超时或报告损坏均失败。前台手势和剪贴板测试必须串行、保持焦点。

`-TempRootFailure`现在依次运行正常启动、无效TEMP、注入创建失败及注入写入失败，后三项要求中文提示、无课堂窗口及退出10，正常项要求退出0并复用会话目录；退出后检查会话目录清理。测试EXE入口为 `--test-session-startup <normal|invalid|create|write> <以lasso-test-data结尾的目录>`；故障配置和自动关闭提示不进入产品入口。系统环境不被修改。旧qFatal报告仅是历史复现证据，不能再作为当前验收标准。

脚本专项使用隔离目录及无界面的子进程测试替身，覆盖配置空格、缺失键、歧义、编码、重复运行、旧报告、缺失/损坏报告、非布尔通过值、非零退出及超时。以下旧章节保留历史证据，其旧命令须按本节新增RuntimeSource参数及新路径执行。

实际产品可见窗口补验发现：启动失败提示激活应用时，既有ApplicationActivate处理访问尚未创建的boardController；隐藏启动的早期探针未覆盖。`activation-red`新增显式激活事件后复现退出-1073741819；失败分支移除课堂eventFilter并断开receivedMessage后，`activation-fixed`四场景通过，额外发送Shift按下/释放与文件消息均安全。此隔离只发生于终止启动的失败分支，不改正常课堂事件处理。首轮内部包标记拒绝分发，r2重新打包；不要使用首轮readiness候选。

## 第二轮review补修的可重复验证

入口已纳入仓库：`scripts/run-hardening-tests.ps1`。从仓库根目录运行：

```powershell
pwsh -NoProfile -File scripts/run-hardening-tests.ps1 -Run final -Scale 1 -CopyOnly
pwsh -NoProfile -File scripts/run-hardening-tests.ps1 -Run temp -TempRootFailure
# 完整课堂回归：去掉 -CopyOnly；缩放使用 1、1.25、1.5、2
```

需要先构建 `PDFBoardTests.pro`。脚本采用独立目录 `releases/hardening-review-test-runtime`（初次从保留的preview15-trial复制实际便携运行库）、隔离PATH与测试数据；每次Run应使用新名称，证据保存在 `build-baseline/hardening-review-<Run>/scale-<Scale>/lasso-test-data`。前台输入回归期间不可切换窗口。测试报告缺失、断言失败或进程异常退出均不得算通过。

`-TempRootFailure` 是独立子进程阶段，不计入课堂断言数；在测试数据中创建普通文件作为不可用临时目录，仅子进程修改TMP/TEMP。本机MSVC运行库预期qFatal退出码为-1073740791且stderr含指定诊断；子进程返回4表示没有触发预期错误，必须判失败。报告位于数据目录上一级 `hardening-temp-root.json`，保留实际退出码与测试EXE哈希。此报告通过只证明复现旧风险，不代表友好启动失败处理已完成，也不代表其他系统的退出码相同。

`tests/data/legacy-single-child.svg` 随测试QRC嵌入，来源与局限见同目录README。媒体/控件测试不加载实际网络或动画资源；验证拒绝发生在任何clone前。入场后故障测试同时检查已有重做分支可继续使用。

本轮候选目录 `releases/stability-copy-hardening-review-trial`，ZIP `releases/PDFBoard-preview15-copy-hardening-review-local-trial.zip`；保留原候选。包内DevelopmentPackage=true仍表示本地开发交付渠道，不能用于宣称正式发布验收通过。

诊断补充：首轮200%完整回归出现系统剪贴板占用诊断和异常退出，报告保留在 `hardening-review-final/scale-2`。临时 `--test-failed-shutdown` 探针使用既有CDB缩小复现，修复前调用栈保存在 `build-baseline/hardening-review-delegate-red-debugger.log`，修复后日志见 `hardening-review-delegate-fixed-console.log`。定位为媒体对象析构后委托仍查询scene；用户授权的局部修复依靠QObject自动断连。临时入口已删除，正式测试保留媒体/控件销毁检查。测试链接可使用本机 `QMAKE_LFLAGS+=/DEBUG` 生成诊断PDB，不进入便携分发包；不能把调试器退出码当成被调试程序通过证据。
## 拷贝稳定性候选（2026-10-22）

当前实现分支 `codex/stability-copy-hardening`，基线 `714a9b1`。完整证据见 PROJECT-STATUS 的本轮章节，旧章节仅代表历史运行。运行库目录 `releases/hardening-test-runtime` 与课堂副本隔离；本机辅助脚本 `build-baseline/run-hardening-tests.ps1 -Run final -Scale 1`（另外三档1.25/1.5/2）配置隔离PATH、旧钢笔参数和以lasso-test-data结尾的数据目录。构建前初始化vcvars64，使用进程级 `_CL_=/Z7`；测试目标为 `nmake /NOLOGO /f Makefile.Tests release`。

测试EXE支持 `--test-copy-only --shutdown-after-tests`，仅执行拷贝专项，不能替代完整课堂回归。`tests/CopyHardeningIntegration.h` 的友元访问器仅供测试配置每次操作的故障回调；生产没有用户设置或环境变量故障开关。故障覆盖首项、中间、末项对象/资源及部分写入，校验场景、原件、选区、撤销栈与资源文件集合不变。真实Qt按键路由覆盖画布文字编辑剪贴板操作。嵌套组保存重开同时核对身份、结构、叠放、像素、世界坐标和透明度。

仅测试EXE提供 `--test-temp-root-failure <隔离测试文件路径>`，在子进程修改TEMP/TMP并调用实际会话目录创建路径，验证现有qFatal；不修改系统环境。最终四档报告目录 `build-baseline/hardening-final/scale-*/lasso-test-data`；最后对象注入边界补充报告 `build-baseline/hardening-supplementary/scale-1/lasso-test-data`。两组私人PDF样本缺失显式跳过；故障注入不等于实际权限/满盘或实机验证。

交付目录 `releases/stability-copy-hardening-trial`，ZIP `releases/PDFBoard-preview15-copy-hardening-local-trial.zip`。本地提交后从干净源码构建主程序，使用 `scripts/stage-windows.ps1 -UseDefaultDataDirectory`；运行库源为已解压preview.14完整包。构建清单记录提交、SourceDirty=false及主程序哈希；外部 `build-baseline/hardening-delivery.json` 记录ZIP哈希和打包验证。不得将测试的绝对DataDirectory带入分发包。

## 功能收束候选（2026-10-22）

分支 `codex/stability-feature-reduction` 从显示适配基线 `59bd60a` 建立，不合并 `codex/lasso-direct-duplicate`。本轮测试运行目录 `releases/stability-test-runtime` 使用 preview.14 实际运行库，隔离 PATH；报告为 `build-baseline/reduction-uninterrupted/scale-*/lasso-test-data/lasso-results.json`。运行脚本 `build-baseline/run-reduction-tests.ps1` 为忽略的本机辅助文件，启动前写入旧钢笔启用及极端参数，验证产品忽略这些配置。

交付目录为 `releases/stability-feature-reduction-trial`，压缩包为 `releases/PDFBoard-preview15-stability-local-trial.zip`；使用 `stage-windows.ps1 -UseDefaultDataDirectory`，不带本机绝对 DataDirectory。产品构建在本地提交后再执行，包内 build-manifest.json 必须包含准确提交与 SourceDirty=false。学校 `preview15-trial` 和历史套索包均不替换。

底层钢笔兼容测试仍通过测试代码直接构造旧钢笔笔迹；这不是产品可达入口。长按测试在前置最小化测试后明确恢复画布焦点，避免 sendEvent 合成按下没有真实点击焦点恢复；没有放宽长按阈值或修改普通笔算法。


## preview.15 本机开发补充（2026-10-22）

本机源码为 `D:/PDFBoard`，工具链位于同级 `D:/.tools`，第三方源码为 `D:/OpenBoard-ThirdParty`。本轮发现 Qt 6.9.1 缺少 Multimedia 开发模块，使用仓库现有 `.venv-setup/Scripts/python.exe -m aqt install-qt windows desktop 6.9.1 win64_msvc2022_64 -O D:/.tools/Qt -m qtmultimedia --archives qtmultimedia` 补齐；没有增加产品运行依赖。构建继续使用进程级 `_CL_=/Z7`。

独立试用目录为 `releases/preview15-trial`，数据为 `build-baseline/preview15-trial-data`；测试运行目录为 `releases/preview15-test-runtime`，分档数据目录必须以 `lasso-test-data` 结尾。运行库来源为本机已解压的 preview.14 完整包，不使用 Qt SDK DLL 替代。实际验证结果见 PROJECT-STATUS；临时运行脚本和报告不提交 Git。

测试程序支持 `--shutdown-after-tests --test-settings-only`，只运行设置窗口布局、触摸滚动、保存/取消与参数回归，并输出带 `scope: settings-only` 的 `lasso-results.json`。该入口不包含完整课堂回归，也不存在于正式程序；判断结果须同时检查进程退出码和报告 `passed`。

候选版本日志保留在 CHANGELOG“未发布”时，离线发布规则中的“当前版本具有带日期发布说明”检查会拒绝发布；正式发布前按 RELEASING 完成版本占用检查和日志归档，不为通过检查提前伪造发布日期。

当前验证主线：Windows x64 / C++17 / Qt Widgets / qmake。下面的路径结构是现有脚本的要求，不代表工具已经随仓库提供。开发不需要 COS 授权或发布签名私钥。

## 1. 新电脑准备

建议使用以下结构；工作区可以不在 D 盘，但保持同级关系：

```text
workspace/
  OpenBoard-master/        本仓库
  OpenBoard-ThirdParty/    单独获取的上游依赖仓库
  .tools/
    Qt/6.9.1/msvc2022_64/
    VSBuildTools/
  PDFBoard/               本地运行副本，不是源码
  build-baseline/         本地验证报告，不提交
```

已使用的工具链：Visual Studio 2022 Build Tools、MSVC 14.44.35207、Windows SDK 10.0.26100.0、Qt 6.9.1 msvc2022_64。Qt 需包含 base、svg、qt5compat、multimedia、webengine、webchannel、positioning、imageformats、shadertools、serialport；测试还用 Qt gui-private。保留组件安装记录，不能只拷贝 qmake.exe。

第三方仓库是 `https://github.com/OpenBoard-org/OpenBoard-ThirdParty.git`，本机核对提交为 `85a0ce6cc7660ea5b439d936c8fe8667580cbbb2`。获取后核对提交及 `libs.pri` 所需文件；记录任何本地依赖调整。主应用会链接该目录的依赖并构建 QuaZip。

打包另需 OpenBoard 1.7.7 的完整 Windows 运行目录，默认 `C:\Program Files\OpenBoard`。`stage-windows.ps1 -RuntimeSource` 可指定其他位置。当前不能承诺仅克隆源码即可自动取得、编译全部依赖。

脚本仍固定 `.tools` 工具布局，VC++ 重分发目录还固定为 `14.44.35112`；新机安装版本不符时必须检查并调整相应脚本，不能拷贝名称相近的 DLL 蒙混通过。不要全局修改 PATH 来掩盖依赖问题。

## 2. 构建与独立运行

以下命令从仓库根目录执行。CMD 构建脚本自行初始化 MSVC 环境：

```powershell
cmd /c scripts\build-windows.cmd
```

它构建 QuaZip、主程序、独立更新器和平台诊断工具。预期输出：

- `build/win32/release/product/OpenBoard.exe`
- `build/updater/PDFBoardUpdater.exe`
- `build/plugin-probe/PDFBoardCheck.exe`

不要直接运行只有 EXE 的构建目录。新建独立运行目录，例如工作区 `dev-runtime`，再打包：

```powershell
$workspace = Split-Path (Get-Location).Path -Parent
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\stage-windows.ps1 -Destination (Join-Path $workspace 'dev-runtime') -DataDirectory (Join-Path $workspace 'dev-data')
```

上例从仓库根目录计算绝对路径，避免配置中相对数据目录随启动位置变化。`-ExecutionPolicy Bypass` 仅作用于这次 PowerShell 进程。完整启动 `dev-runtime/PDFBoard.exe`；不要覆盖老师正在运行的副本。

对外便携目录使用 `-UseDefaultDataDirectory`，不带开发机 DataDirectory 覆盖。打包会从本地运行资源复制依赖并生成完整性清单，不等于完成兼容性验收。`--classic-ui` 是上游对照入口，不是课堂产品功能或常规验收模式。

## 3. 测试

### 课堂集成

```powershell
cmd /c scripts\build-tests.cmd
```

正常主程序构建完成后，另建 `lasso-test-runtime` 和**绝对路径且末尾为 `lasso-test-data`**的数据目录。用 staging 脚本生成该运行副本，再将 `build/win32/release/product/PDFBoardTests.exe` 复制到该副本并命名为 `PDFBoard.exe`，运行时传 `--shutdown-after-tests`。不要复制到普通运行目录。

测试拒绝错误的数据目录。主要结果为数据目录的 `lasso-results.json`，另有专项报告；检查进程退出码、失败项和跳过项。它通过真实视口的合成事件覆盖套索、触摸、形状、设置、保存等；无法替代硬件触屏测试。私人 PDF 缺失时部分检查会跳过，不能声称完整 PDF 样本集已通过。

### 发布规则（离线，无密钥）

```powershell
python -I -S scripts/update/release_policy.py
python -I -S tests/update/test_release_policy.py
```

需要 Python 3；选用本机明确的解释器路径。发布相关 Python 只用标准库，`-I -S` 隔离用户模块和 site-packages。

### 更新器

在已初始化 MSVC 和 Qt PATH 的 CMD 中，从 `tests/update` 分别运行 `qmake CoreTests.pro` / `qmake DownloadTests.pro` / `qmake NetworkSmoke.pro` / `qmake FakeApp.pro`，每次紧接 `nmake /NOLOGO`，输出位于 `build/update-tests`。测试运行库使用**便携包的 Qt 库**，不要因为构建用了 SDK 就假定 SDK DLL 等价。

- `UpdateCoreTests.exe <签名清单> <报告文件> <预期序号>`：签名、路径、校验、安装回退。清单必须匹配编译进测试的公钥。
- `DownloadTests.exe`：模拟网络响应，不需要连 COS。
- `NetworkSmoke.exe <新的输出目录>`：会联网读取当前 COS 清单并下载/续传主程序，产生流量，不发布内容。
- `python -I -S tests/update/end_to_end.py --key <本地测试签名密钥> --output <新的隔离目录>`：真实更新器与假应用的独立进程测试。脚本从工作区 `PDFBoard` 取实际库，需预先准备。它目前需与测试公钥配套的本地 DPAPI 密钥；无密钥的新开发者注明此项未执行，不索取生产私钥。后续可另建隔离测试密钥与对应测试二进制。

完整上线仍需从已分发旧包实际升级，见 [发布规范](../../RELEASING.md)。

启动确认回归：在 `tests/update` 用 `qmake StartupTests.pro` 和 `nmake` 构建后运行 `StartupTests.exe`。测试错误令牌、版本、损坏记录及事件循环前的同步确认。

`python -I -S tests/update/real_close.py --runtime <已分发便携目录> --key <本地签名密钥> --output <全新绝对路径>` 会复制完整运行库，以已分发更新器安装本次 `PDFBoardTests.exe`，验证真实关闭钩子及正常关闭后的事务成功状态。不会运行或修改输入目录；签名清单只用于本地测试，不上传。测试程序的 `--test-update-close` 还可在独立、有效探测事务中验证缺少 health.json 时的同步确认。仅测试目标包含这些入口。

### 依赖与 PDF

`python -I -S scripts/portable-audit.py <便携目录> --dumpbin <dumpbin.exe绝对路径> --output <报告路径>` 只静态检查当前系统可解析的 PE 依赖，不能证明旧 Windows 兼容。包内 `DiagnoseStartup.cmd` 提供运行诊断。

PDF 专项入口见 [字体审计记录](../../tests/PDF-FONT-AUDIT.md)。其中历史工具仍有本机路径，换机需先检查并配置，不能直接遍历不属于本任务的讲义。原始样本和审计产物不提交。

## 4. 常见接手问题

| 现象 | 先检查 |
|---|---|
| qmake/nmake 找不到 | `.tools` 布局、MSVC 环境和 Qt 架构，不要混用 MinGW |
| 无法加载 Qt platform plugin | 完整解压、`platforms/qwindows.dll`、`qt.conf`、依赖和启动诊断；不要只补一个来源不明 DLL |
| 中文 PDF 显示异常 | `resources/poppler-data`、字体嵌入情况与相同文件的独立渲染对照 |
| 点击更新后仍旧版 | 核实实际 EXE 路径、版本、`.pdfboard-update` 事务和 runner 依赖；尤其原版 9 |
| 新程序不符合新源码 | 构建提交、实际运行路径和哈希；不要仅看旧 build-manifest.json 判定更新后的版本 |
| 测试拒绝启动 | 测试 EXE 是否放在独立完整运行目录，数据路径是否确实为 lasso-test-data |

CFF adaptor 的既有 LNK4217 警告有历史记录，新增警告仍需分析。qmake 的 release 配置当前含 `/Od /Zi`，不要把 release 标签理解为已经做过发布性能优化；性能旗标调整是单独任务。

## 5. 换机验收

新电脑至少完成：核对源码提交/脏文件 → 建立依赖 → 全部构建 → 独立完整运行 → 合成课堂回归 → 合成 PDF 保存重开 → 记录跳过的私有样本和密钥测试。前一台机器的二进制、聊天结论或测试报告不能替代这些步骤。贡献、交接格式见 [协作说明](../../CONTRIBUTING.md)。

### 2026-10-19 本机工具恢复记录

已重新安装 VS 2022 C++ Build Tools 到 `.tools/VSBuildTools`（MSVC 14.44.35207，重分发目录 14.44.35112）。本轮环境使用 `/Zi` 遇到 C1902 PDB 管理器不匹配，临时在构建进程设置 `_CL_=/Z7` 后主程序与测试目标编译成功；未修改全局环境或仓库编译选项。独立预览从 `build-baseline/runtime` 取得运行资源，未覆盖日常 PDFBoard 目录。


### 2026-10-19 最终 B 图标试用副本

最终试用 `D:/PDFBoard/approved-b-preview/PDFBoard.exe`；测试运行库 `D:/PDFBoard/approved-b-test-runtime`，配置数据目录末尾为 `approved-b-tests/lasso-test-data`。100% / 150% 分别设置进程环境 `QT_SCALE_FACTOR=1` / `1.5`，运行 `--shutdown-after-tests`，将报告和截图保存到 `approved-b-tests/scale-1` / `scale-1.5`。两次最终运行均退出 0、各 571 项通过。

本机仍用进程级 `_CL_=/Z7` 避开 MSVC PDB 混配问题。正常 qmake 构建后，纯源文件增量可在 vcvars64 环境运行 `nmake /f Makefile.Tests release` 与 `nmake release`；两目标共用部分输出，顺序运行。Qt WebEngine 在受限环境启动曾以 0x80000003 中断，正常桌面权限下的独立测试运行完成，不通过关闭产品安全功能绕过。
## 2026-10-23：无私钥的更新边界复验

`tests/update/updater_boundary.py` 不需要私钥，以实际便携包的更新器与DLL、隔离PATH运行假应用，验证签名篡改拒绝、有效清单缺少暂存文件拒绝、恢复未完成事务。必须给全新输出目录；不会启动或修改源授课程序。它不是成功安装签名新产品的替代证据。

先在MSVC/Qt环境分别构建 `tests/update/CoreTests.pro`、`DownloadTests.pro`、`StartupTests.pro`、`NetworkSmoke.pro`、`FakeApp.pro`，输出 `build/update-tests`。运行库必须复制候选实际DLL；联网测试还必须复制候选的 `tls/` 与 `qt.conf`，仅复制根DLL不足以验证HTTPS。`NetworkSmoke` 只读现有COS通道和blob，不写线上内容。

```powershell
python -I -S tests/update/updater_boundary.py --runtime <实际便携包根目录> --manifest <已下载的原签名stable.json> --fake-app <build/update-tests/FakeApp.exe绝对路径> --output <新的绝对路径>
```

本机14包的真正根目录是 `releases/PDFBoard-v0.1.0-preview.14-windows-x64/PDFBoard`，不可少最后一层。2026-10-23报告：`build-baseline/update-readiness-20261023/core.json`、`download.json`、`network-complete-runtime/results.json`、`boundary-preview14-correct-root/results.json`、`boundary-pre15/results.json`、`boundary-r2/results.json`；发布规则日志 `release-policy.log` 保留当前未发布候选缺少带日期日志的拒绝结果。汇总 `summary.json`。

旧 `end_to_end.py` 的运行库路径仍是历史布局，且它与 `real_close.py` 均依赖匹配公钥的签名私钥。本轮缺失该私钥，未执行这些入口；不得直接套用旧成功记录。恢复签名能力后，须先修订其运行库来源为显式候选路径，并使用全新输出目录，再执行完整实际升级验收。

## 1.0.0候选打包与签名（2026-10-23）

新工具 `scripts/update/new-signing-key.ps1` 与 `restore-signing-key.ps1` 需PowerShell7，使用Windows/.NET内置加密，不增加产品运行依赖。私钥路径位于忽略目录 `.release-secrets/`；只提交UpdatePublicKey.h公钥。新建目录拒绝覆盖，ACL限定当前用户和SYSTEM；加密PKCS8备份使用随机恢复码、AES256及PBKDF2-SHA256，恢复后核对公钥。

在干净提交上构建产品、更新器、诊断工具和测试。`stage-windows.ps1 -ReleaseCandidate -UseDefaultDataDirectory` 要求全新输出目录，manifest记录DevelopmentPackage=false、ReleaseStatus=candidate-awaiting-school-acceptance，不能解释为已上线。`release.py prepare` 只生成本地签名清单与blob；禁止执行publish。证据保存在 `build-baseline/v1-preparation-20261023/`。

`end_to_end.py`现要求显式 `--runtime <候选便携包>`，只使用包内运行库，输出目录必须不存在；不回退SDK运行库。`real_close.py`继续使用隔离真实测试应用验证安装后正常关闭确认。签名测试使用新密钥或已恢复的工作副本，旧密钥缺失不再被误记为新签名链路已经通过。

### 1.0.0最终本地证据索引

产品/签名文件以70dcb32为源码提交，后续仅文档验收提交不代表重新构建。最终候选为 `PDFBoard-1.0.0-candidate-final2`；中间候选保留但不可误用于上传。打包期间发现并清理继承的preview.15测试说明、非运行必需的.lib/.exp及备用OpenBoard.config内的开发DataDirectory；没有修改课堂源码。

- `build-baseline/v1-preparation-20261023/delivery.json`：产物、哈希、运行库一致性及未验收项。
- `release-policy-final.log`、`update-unit-exits.json`、`core-final-manifest.json`、`download.json`：离线规则、签名拒绝、安装核心和下载；最终两次prepare清单哈希相同。
- `end-to-end-final/results.json`、`real-close-final/results.json`、`actual-product-update/results.json`：模拟回退、真实测试应用关闭、实际产品安装。actual-product-update保留安装后healthy事务，人工关闭后再核对EXE。
- `build-baseline/hardening-runs/v1-final/<运行ID>/scale-*/run-summary.json`：四档各875项、2组私人样本跳过。
- `build-baseline/hardening-runs/v1-startup-final/<运行ID>/scale-1/run-summary.json`：正常、无效TEMP、创建失败、写入失败。
- `product-smoke-final/normal-result.json`、`dependency-audit-final.json`、`integrity-final2.log`：最终同哈希产品启动退出0、73项PE审计、75项完整性检查。

所有报告、ZIP和签名输出仍在忽略目录，不把测试数据或密钥加入Git。每个新测试使用独立目录；前台测试已结束，不需要继续占用桌面。
