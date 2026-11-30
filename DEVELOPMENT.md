# 开发、构建与验证

Windows 10 兼容配置使用独立 SDK、第三方树与输出目录，具体重建、打包和测试入口见 [兼容构建配置](docs/COMPAT-BUILD.md)。原默认构建入口保留；不要混用两套生成文件或运行库。

维护版本仅1.0；preview.14停止维护，旧包保留不代表需要为其回补或专门回归，详见 [有效决策](DECISIONS.md)。

当前验证主线：Windows x64、C++17、Qt Widgets、qmake。先读 [当前状态](PROJECT-STATUS.md)；这里维护可重复的操作，具体历史运行见 [开发证据归档](docs/archive/DEVELOPMENT-2026-10-23-before-launch.md)。绝对路径和版本化包名均是本机示例，不是他机通用路径。

运行库许可清点使用 `scripts/audit-runtime-materials.ps1`；原文采集使用标准库脚本 `scripts/collect-runtime-license-texts.py`。Qt SDK参考目录使用 `scripts/build-qt-notice-catalog.py`，不得作为实际二进制SBOM；采集工具仅写入新资料目录，stage将资料加入新包；命令、结果与未完成项见 [许可核对记录](docs/RUNTIME-LICENSE-AUDIT.md)。

## GitHub 免费 Windows 自动编译

[编译记录](https://github.com/joeyz1729/PDFBoard-source/actions/workflows/windows-build.yml) 对应每次 main 分支推送，也可在 Actions 页面手动运行。使用公开仓库的标准 Windows Server 2022 机器、MSVC 2022、官方 Qt 6.9.1 x64 SDK 和固定提交的 OpenBoard-ThirdParty。每次从源码生成主程序、更新器和诊断工具。

启动检查先校验官网 1.0.1 完整包的 SHA256，再将临时目录中这三个程序换成本次编译结果并逐个核对哈希。只有新主程序完成初始化、返回本次专属启动确认值，任务才通过。运行摘要列出三个程序的 SHA256。

这个工作流用于验证源码构建，不发布安装包。只读权限、无签名密钥，不写网站或更新通道。运行结束后临时产物随机器释放。旧版 Windows 的正式兼容配置及测试见下方开发指南；此云端运行本身不能证明在 Windows 10 1607 上正常运行。

## 1. 新电脑准备

建议使用以下结构；工作区可以不在 D 盘，但保持同级关系：

```text
workspace/
  PDFBoard/                本仓库
  OpenBoard-ThirdParty/    单独获取的上游依赖仓库
  .tools/
    Qt/6.9.1/msvc2022_64/
    VSBuildTools/
  dev-runtime/             本地运行副本，不是源码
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

正常主程序与测试目标构建完成后，使用实际候选便携包运行库。示例路径为本机现有候选；换机替换成自己准备的完整目录：

```powershell
pwsh -NoProfile -File scripts/run-hardening-tests.ps1 -RuntimeSource releases/PDFBoard-1.0.0-candidate-final2 -Run classroom -Scale 1
pwsh -NoProfile -File scripts/run-hardening-tests.ps1 -RuntimeSource releases/PDFBoard-1.0.0-candidate-final2 -Run startup -TempRootFailure
pwsh -NoProfile -File tests/Test-HardeningRunner.ps1
powershell.exe -NoProfile -File tests/Test-HardeningRunner.ps1
```

按需另跑 1.25、1.5、2 缩放档；前台触摸、手势和剪贴板测试必须串行，提前协调桌面不被操作。脚本每次新建独立运行库和报告，数据以 `lasso-test-data` 结尾，核对 DLL 和报告有效性，不覆盖输入候选包。

报告在 `build-baseline/hardening-runs/<Run>/<UTC时间-随机ID>/scale-<Scale>`；检查本次退出码、JSON、失败和跳过项。`-TempRootFailure` 覆盖正常、无效目录及创建/写入失败：正常退出0，失败中文提示后退出10，无半初始化课堂窗口。故障注入只存在测试目标。旧 qFatal 探针不再是当前验收方式。

`-CopyOnly` / `-SettingsOnly` 仅覆盖专项，不替代完整回归。私人样本缺失必须明确跳过；合成触摸不能替代真实设备。

旧系统虚拟机入口为 `tools/compat-probe/guest-classroom.ps1`，只接受本轮 PB-COMPAT 测试机名和独立数据目录。以探针输出的 `screenDevicePixelRatio` 和逻辑屏幕尺寸记录实际缩放：Windows 150% 时 `QT_SCALE_FACTOR=1` 仍为 150%，不能写成 100%。虚拟机之间无共享剪贴板，单台机内仍串行。`-ExpectFailedShutdown` 仅供测试：故意加入一条末尾失败，要求恰好该条失败、退出 2、完整关闭日志及会话清理；不计为课堂通过。`-Startup` 单独验证正常/无效目录/创建失败/写入失败。

`QtCompatProbe --test-platform-policy` 无需前台验证平台选项边界；常规 probe 同时检查字体枚举、实际解析到的中文字体、DPR、合成输入及回环网络。非零 glyph 编号不能单独证明中文显示正确，仍需复核截图。窗口几何检查生成 `settings-native-geometry.json` / `update-native-geometry.json`，其对照结果写入失败也判失败。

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
- `python -I -S tests/update/end_to_end.py --runtime <实际候选便携目录> --key <本地测试签名密钥> --output <新的隔离目录>`：真实更新器与假应用的独立进程测试。脚本只从显式指定的实际候选目录取运行库，不回退 Qt SDK；输出目录必须不存在。它目前需与测试公钥配套的本地 DPAPI 密钥；无密钥的新开发者注明此项未执行，不索取生产私钥。后续可另建隔离测试密钥与对应测试二进制。

1.0 采用已批准的手动换包迁移，不要求旧14通过新签名自动升级。新签名链路需独立安装/回退验收，上线后再核对实际下载；见 [发布规范](RELEASING.md)。

启动确认回归：在 `tests/update` 用 `qmake StartupTests.pro` 和 `nmake` 构建后运行 `StartupTests.exe`。测试错误令牌、版本、损坏记录及事件循环前的同步确认。

`python -I -S tests/update/real_close.py --runtime <已分发便携目录> --key <本地签名密钥> --output <全新绝对路径>` 会复制完整运行库，以已分发更新器安装本次 `PDFBoardTests.exe`，验证真实关闭钩子及正常关闭后的事务成功状态。不会运行或修改输入目录；签名清单只用于本地测试，不上传。测试程序的 `--test-update-close` 还可在独立、有效探测事务中验证缺少 health.json 时的同步确认。仅测试目标包含这些入口。

独立配置构建时，`real_close.py --test-binary <本配置的PDFBoardTests.exe>` 与 `end_to_end.py --fake-app <本配置的FakeApp.exe>` 显式传入相应产物；报告记录实际测试字节的哈希。默认入口仍保留原构建目录。offscreen 的关闭钩子测试不替代原生 Windows 产品启动；旧系统真实产品/本地签名安装探针见 `tools/compat-probe/guest-product.ps1`。

### 依赖与 PDF

中文兜底字体源、固定提交、许可证及派生规则在 `resources/cjk-fonts/SOURCE.md`；随包字体直接纳入Git，构建不联网下载。`scripts/prepare-cjk-fonts.py` 使用独立环境中的fontTools 4.60.1从校验通过的上游字体生成常规400字重静态字体；不裁剪字符。stage核对每个字体SHA256并将版本清单写入包清单。验证见 `docs/CJK-FALLBACK.md`。

`python -I -S scripts/portable-audit.py <便携目录> --dumpbin <dumpbin.exe绝对路径> --output <报告路径>` 只静态检查当前系统可解析的 PE 依赖，不能证明旧 Windows 兼容。包内 `DiagnoseStartup.cmd` 提供运行诊断。

PDF 专项入口见 [字体审计记录](tests/PDF-FONT-AUDIT.md)。其中历史工具仍有本机路径，换机需先检查并配置，不能直接遍历不属于本任务的讲义。原始样本和审计产物不提交。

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

新电脑至少完成：核对源码提交/脏文件 → 建立依赖 → 全部构建 → 独立完整运行 → 合成课堂回归 → 合成 PDF 保存重开 → 记录跳过的私有样本和密钥测试。前一台机器的二进制、聊天结论或测试报告不能替代这些步骤。贡献、交接格式见 [协作说明](CONTRIBUTING.md)。


## 6. 候选打包与密钥

`stage-windows.ps1 -ReleaseCandidate -UseDefaultDataDirectory -RuntimeSource <完整运行库> -Destination <全新目录>` 要求干净源码提交和新目录。DevelopmentPackage=false 不代表已发布；候选状态仍须写明。产品源码提交与后续文档提交分别记录，不用当前 HEAD 冒充旧 EXE 来源。

`scripts/update/new-signing-key.ps1` / `restore-signing-key.ps1` 使用 PowerShell 7 和 Windows/.NET 加密，仅发布维护者使用。常规开发不需要生产私钥；不要重新生成已使用的签名身份。密钥不进入仓库、包或日志，加密备份与恢复码须分别离线保管。

`release.py prepare` 只生成本地输出，`publish` 是另行授权的上线操作。准备流程及手动迁移边界见 [发布规范](RELEASING.md)。

## 7. 网站和教师材料

```powershell
python -I -S scripts/build-launch-materials.py --output build-baseline/launch-materials/local-r1
```

输出必须是新目录；直接打开其中 `site/index.html`、`site/guide.html`。网站无需 npm 或联网字体；教程源和离线材料共用文件。维护与验证见 [site/README.md](site/README.md)，上线待办见 [发布清单](docs/LAUNCH-CHECKLIST.md)。不要修改已发候选包来塞入新说明。

2026-10-23：经用户授权安装Community 2022基础编辑器（安装退出码0、完整可启动），未添加C++工作负载，现有Build Tools构建链不变；无需改变VS Code工作方式。

## 网站生成与验证

`python -I -S tests/test_launch_materials.py` 验证公开候选与正式发布边界；生成使用 `scripts/build-launch-materials.py --output <全新目录>`，随后运行 `scripts/check-launch-materials.py <目录>`。仅发布生成的site目录，不重复构建软件。线上地址和部署路径见 [网站部署记录](docs/WEBSITE-DEPLOYMENT.md)。

## Windows 10 兼容实验环境（2026-11-07）

兼容分支在独立工作区中准备，未替换本文原有构建入口。旧脚本依赖工作区上级目录布局，在新工作区不应直接运行：必须先完成依赖和构建输出参数化。当前只有独立 [原生加载探针](tools/compat-probe/README.md) 可单独构建，其输出不进入教师包。镜像、虚拟磁盘、运行库和原包哈希记录位于忽略目录，索引见 [兼容记录](docs/WIN10-COMPATIBILITY.md)。

最终兼容试用包的产品提交、EXE/ZIP哈希、各系统报告与未测边界见 [74c3349交付记录](docs/COMPAT-DELIVERY-74c3349.md)。本地维护记录和VM脚本后续提交不改变该包的源码身份；不要把HEAD当作已打包源码。VM课堂脚本采用独立600秒预算，具体参数、真实保存确认与诊断见 `tools/compat-probe/README.md`。

## 教师便携ZIP路径检查

`stage-windows.ps1` 在独立目录中调用 `python -I -S scripts/portable_paths.py compact <新目录>`，缩短许可路径并校验catalog。只接受未混入旧路径的资料树；不能原地修改授课副本。压缩目录固定 `PDFBoard/`，ZIP基本名不超过32字符，归档相对路径预算120个UTF-16单元。发布前运行 `python -I -S scripts/portable_paths.py check <zip>`，再在Windows自带压缩文件夹中实测，不能用Python解压代替资源管理器验收。

仅修订既有候选包装时：从干净提交执行 `python -I -S scripts/portable_paths.py repackage <原zip> --sha256 <原SHA256> --output <全新短名zip> --revision <唯一打包修订>`。保持原产品身份，记录打包提交、来源ZIP、新哈希，原包不改；本轮不用于正式自动更新发布。测试入口：`python -I -S tests/test_portable_paths.py`。
