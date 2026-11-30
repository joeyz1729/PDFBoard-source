> 历史快照：2026-10-23 上线材料整理前。下文是当时记录，不是当前指令；相对链接已适配归档位置。

# 当前项目状态

核对日期：2026-10-23。当前源码为 1.0.0 正式发布候选，未发布；具体发布内容以 [更新日志](../../CHANGELOG.md) 和源码为准。历史进展见 [开发历史](../../DEVELOPMENT-STATUS.md)。

## 1.0.0候选准备（2026-10-23，尚未上线）

最终产品提交 **70dcb32**；独立目录 `releases/PDFBoard-1.0.0-candidate-final2`，ZIP `releases/PDFBoard-v1.0.0-windows-x64-local-candidate.zip`（246141824字节、3002个文件）。EXE SHA256 `7804EC32EADCBE215B6985CA4591DCD962839243E677B8FD393207DA1EABCC26`；ZIP SHA256 `536788C9980121301B878D2F52A8C6851F83F65555B1207EDF957972AF11B1AF`。本地更新清单在 `releases/prepared-1.0.0-final2-local`，2999项，状态prepared；旧的1.0.0中间目录仅作过程证据，不用于发布。交付汇总 `build-baseline/v1-preparation-20261023/delivery.json`。

本轮实际验证：四档课堂回归各875项通过、各跳过2组缺失私人PDF样本；新增更新关闭取消检查通过。测试目标来源7175d41，最终70dcb32只补打包说明和备用配置清理，src/tests与7175d41无差异，最终运行库DLL与受测包逐项相同。最终发布规则8项通过、更新核心23项通过、模拟下载10项通过、启动确认专项通过、更新器进程9项通过；新旧公钥互拒符合预期。四种启动场景通过，200%窄底栏、更新窗口及设置窗口截图已复核。

最终产品EXE单独启动退出0；新签名清单实际安装该EXE、启动确认与人工正常关闭后事务仍healthy，EXE哈希保持一致。该安装演练的旧程序为测试替身，不是旧14；旧预览版改为手动换包是用户批准的迁移方案。真实测试应用安装关闭回归同样通过。73个二进制依赖无缺失、75项便携完整性通过；全部2999个签名blob及3002个ZIP文件逐一核对；无密钥、测试EXE、过期测试说明、开发导入库或开发数据目录。PDFBoard.config及备用OpenBoard.config均不携带本机DataDirectory。14、pre15、r2及既有包的记录哈希未变。

新密钥加密备份已恢复并用于签名，生产公钥验签通过；本机备份仍需维护者另行离线保管，不能据此宣称异地备份完成。真实学校、USB和分发安全验收仍待用户反馈；尚未推送、创建标签/Release或修改COS。候选日期不是实际上线记录，若发布日期变化须在批准后更新日志并重新归档。

用户授权准备正式版本身份、新签名密钥与本地包，等待r2学校反馈后决定上线。版本为1.0.0、资源版本1,0,0,0、更新序号17（保留15/16历史测试编号）。GitHub只读核对未发现1.0.0标签或Release；上线前仍须再次核对。此次不推送、不上传COS、不创建Release。

课堂功能以r2产品提交343c7a5为基线，只改变版本与更新验签公钥；普通笔、保存和交互代码不变。新增密钥生成/恢复工具，私钥DPAPI加密，本机同时存放加密PKCS8备份与恢复码，均排除Git和分发包。加密备份恢复已验证；仍需维护者将备份和恢复码分别离线保存，不能把同盘副本当异地备份。

旧14/pre15/r2不信任新签名，按用户决定通过完整ZIP手动换用正式版；本轮不修改旧程序和线上通道。新正式候选的安装、回退、真实关闭确认及课堂回归以本轮后续证据为准，不沿用历史数量。本地签名清单仅为prepared，不能据此宣称已发布。学校验收与实际分发安全检查尚待完成。

## 正式1.0前修订候选（2026-10-23）

### r2发布前更新检查（2026-10-23，本地、未发布）

用户携带r2到学校验收；本轮不修改产品代码、版本身份或学校包，不推送、不上传COS、不创建Release。产品仍对应 `343c7a5`。新增测试入口为 `tests/update/updater_boundary.py`，全部证据位于 `build-baseline/update-readiness-20261023/`。

- 重新构建更新专项程序，使用r2实际DLL、TLS插件和隔离PATH。安装核心23项、下载模拟10项及启动确认专项退出0；真实COS只读下载、断点续传、解压哈希验证通过，读到当前通道仍为preview.14。初次测试目录漏复制TLS插件导致网络失败，补齐实际包插件后通过，未改产品包。
- 14、已发pre15、r2各自的原更新器副本，在假应用上执行签名篡改拒绝、缺失安装文件拒绝和中断恢复，每组19项通过，源运行库未变。此证据不等同于旧产品完整升级到新产品。
- r2依赖审计73个二进制无缺失；ZIP内3004个文件与候选目录逐项相同，14/pre15及既有候选的记录哈希均未变化。详见 `package-verification.json`、`dependency-audit.json`。
- 发布规则8项中7项通过，当前候选缺少带日期版本日志的一项按预期拒绝；不能记为全部通过，也不为通过检查提前生成发布日期。正式版本、递增序号与日志归档仍需最终发布阶段确认。
- 用户明确确认重装后没有保留原发布签名私钥。因此本轮不能生成供旧14/pre15接受的新签名清单，实际旧包到新候选的安装重启、保存取消与整条失败回退演练尚未完成。COS访问权限不是签名私钥，已发布公钥与签名清单也不能恢复私钥。不降低验签，不擅自更换公钥；若无法找回原密钥，需另行决定手动分发完整包和新签名信任迁移，再验证新的更新链路。

真实一体机、长期授课、USB直跑和实际获取/启动/更新路径安全检查仍待验收；不将未验收说成已发现故障。本轮测试和文档改动不需要替换r2。

实际产品可见提示补验发现启动激活事件会访问空画布控制器，新增显式事件回归在activation-red复现后，局部隔离终止启动时的课堂事件与文件消息。activation-fixed及startup-r2-ps51四场景通过；最终重新跑readiness-r2-final四档全绿。首轮内部ZIP改名为 `PDFBoard-preview15-readiness-rejected-startup-test.zip` 并标记不可分发，最终仅交付r2；已分发pre15无变化。失败及修复证据见DEVELOPMENT。

分支 `codex/1.0-readiness` 从 `0ad01cb` 建立；已给老师的pre15对应 `f73d0fd`，本轮保留其目录和ZIP。新增启动会话目录预检及试写，失败在创建课堂窗口前显示中文提示并退出10，不再走qFatal，不换备用位置。普通笔、PDF保存、拷贝交互和更新流程未修改。

测试脚本显式使用候选运行库，每次独立运行/数据/报告目录；按App节写入并核对配置，UTF8无BOM；校验本次报告和退出码。PowerShell 5.1实测暴露Start-Process退出码为空的问题，改为保留进程句柄并禁止空码被当作0。两版PowerShell最终各21项脚本专项通过，含真实子进程异常与超时；报告目录见 `build-baseline/readiness-runner-ps51.log`、`readiness-runner-ps7.log`。

四档100%/125%/150%/200%课堂回归各872项通过、退出0、会话清理成功，每档两组私人PDF样本缺失跳过。汇总 `build-baseline/readiness-verification-summary.json`，原始报告在 `build-baseline/hardening-runs/readiness-r2-final/<唯一运行ID>/scale-*/lasso-test-data`。测试使用本轮 `releases/readiness-validation-source-r2` 的实际便携运行库，运行报告如实记录测试时源码尚未提交；测试EXE SHA256为 `5BBE5ACC446B896436F07392BC53EAF2E2912C97DCD85DF8BAE53240206BE0DD`。已复核启动提示和200%窄设置窗口截图。

最终启动专项使用PowerShell5.1及本轮运行库：`build-baseline/hardening-runs/startup-r2-ps51/20261023T034411882-e516ca54bfdc4fe087d73423f82b7dd6/scale-1/run-summary.json`，正常/无效目录/创建失败/写入失败均通过。沙箱首次正常启动异常记录在startup-first；同程序在正常桌面权限下四场景通过。startup-final-ps51是修复脚本空退出码前的失败报告，保留，不计入最终通过。没有将环境失败重写成产品通过。

交付目标为新的 `releases/readiness-1.0-candidate-r2` 和 `releases/PDFBoard-preview15-readiness-local-candidate-r2.zip`；以完成后的 `build-baseline/readiness-delivery.json` 及包内manifest确认实际干净提交、EXE/ZIP哈希和产品检查结果。保持preview.15候选身份，不发布正式1.0、不推送、不上传COS、不创建Release、不修改更新源。真实一体机、长期授课、U盘直跑及分发安全检查仍待实测。下方pre阶段的暂缓记录是历史取舍，两项修订以本节为准。

## pre试用风险取舍（2026-10-23）

用户决定将f73d0fd对应的既有独立候选包用于正式1.0前的小范围手动试用，并授权把候选分支及本轮决策文档推送GitHub备份。包仍对应f73d0fd，后续文档提交不代表重建包；保持当前源码版本身份。提供preview.14原发布ZIP供保留与回退，不覆盖旧包。本次不创建Release、不改COS或线上更新源，避免打扰正在使用14的老师。

撤销拷贝后自动选回原件的建议不采纳，正式版也不列为待办；用户已明确决定。

大图拷贝性能本次不改；用户同意收到实际卡顿反馈后再测量处理，不新增耗时警告或异步处理。

真实preview.14内部编组夹具本次不补，不作为pre前置条件；用户已确认。现有人工夹具与来源说明保留，不宣称已验证真实旧文件。日常PDF保存重开只要求内容与外观完整，旧批注不会恢复为独立笔迹对象。

用户另行决定已有测试脚本加固暂缓至正式版准备阶段，本次只记录、不改脚本。待办包括独立运行目录、新报告校验、配置替换断言及实际交付包运行库来源。延期期间避免并行运行脚本或复用旧报告目录；本次退出码、报告时间和二进制身份仍需核对。用户不采纳拷贝防连点（正式版也不增加）及不支持对象数量提示，保持现有点击和提示行为，不列为延期待办。

用户确认临时工作目录创建失败时的qFatal退出暂不阻挡正式1.0之前的pre小范围试用，本阶段仅记录、不修改产品代码；正式1.0前重新评估并处理友好提示与安全退出。目前仅有隔离故障注入复现，没有教师现场反馈或发生率数据。此为已知风险延期，不代表该场景通过验收，也不授权推送、打包发布或修改线上更新源。下方2026-10-22记录保留为历史证据，发布阶段取舍以本节及DECISIONS为准。

## 第二轮review补修候选（2026-10-22，未发布）

继续在 `codex/stability-copy-hardening` 上从 `68ec9f5` 补修，保持preview.15身份。课堂拷贝在clone前检查组内媒体/控件，点名提示且整份不执行；失败不破坏原件、选区、资源和撤销历史。副本已入场景时，回滚会先移出场景、清理待删除登记，再删对象和资源，恢复选区及修改标记；撤销命令最后提交，测试验证已有重做分支仍可用。补入人工旧格式单子项组夹具，覆盖打开、移动、拷贝、保存重开、几何/像素和UUID唯一性；不冒充旧EXE生成的真实文档。

测试中发现媒体委托析构仍访问已销毁的QGraphicsItem基类；CDB独立探针定位后，用户追加授权局部移除冗余手动断连，交由QObject自动断连，并增加销毁回归。普通笔、PDF导出、保存确认、更新流程没有修改；本轮也不修复临时目录创建失败的产品体验。

最终验证：`build-baseline/hardening-review-verified/scale-{1,1.25,1.5,2}/lasso-test-data/lasso-results.json` 四档各872项通过，每档进程退出0，显式跳过两组缺失私人PDF样本。`process-result.json` 记录实际退出码及测试EXE哈希；汇总 `build-baseline/hardening-review-verification-summary.json`，正常退出后会话目录均已清理。已复核拷贝与200%窄设置窗口截图。此前 `hardening-review-final/scale-2` 的剪贴板占用诊断、文字粘贴断言失败与访问异常报告保留；CDB修复前栈与修复后探针见DEVELOPMENT，未将旧失败重写成通过。

独立临时目录探针已纳入 `scripts/run-hardening-tests.ps1 -TempRootFailure`，最终报告 `build-baseline/hardening-review-verified-temp/scale-1/hardening-temp-root.json`。预期qFatal退出-1073740791及诊断已验证，明确FriendlyFailureImplemented=false，不计入872项。友好工作目录失败提示与安全退出仍须在正式1.0前独立整改；真实历史文件、真实一体机、长时间授课、U盘直跑及分发安全验收仍待完成。

独立候选目录 `releases/stability-copy-hardening-review-trial`，ZIP `releases/PDFBoard-preview15-copy-hardening-review-local-trial.zip`。交付清单 `build-baseline/hardening-review-delivery.json` 与包内manifest记录干净提交及EXE/ZIP哈希；DevelopmentPackage=true明确为本地候选交付渠道，并不表示正式验收完成。原学校包、功能收束包、68ec9f5候选均保留。不推送、不上传COS、不创建Release、不修改线上更新源。

## 拷贝稳定性候选（2026-10-22，未发布）

分支 `codex/stability-copy-hardening` 从干净提交 `714a9b1` 建立，保持 preview.15 身份。本轮递归重签课堂拷贝对象身份、保留分段笔迹关系和内容层顺序；持久化层统一准备图片/SVG资源，已有资源直接复制，缺失资源仅在完整内存数据有效时补写。创建、读取、写入或部分写入失败整份回滚，原件、选区、撤销历史保持不变。撤销保留重做所需资源，不加入通用回收或异步保存。

截图去掉系统剪贴板死分支，准确恢复渲染质量、缓存和场景上下文。画布文字编辑态真实 Ctrl+C/X/V 路由验证通过，无需修改快捷键实现。普通笔输入绘制、PDF导出、保存确认和更新流程未改。用户另行授权局部修复嵌套组保存读取：保留单子组、组UUID、层级及快照变换/透明度；没有合并跨页剪切分支或修改场景析构。测试退出异常最终定位为测试夹具未解除删除登记，不是产品析构修复。

最终完整回归在100%、125%、150%、200%各853项通过，进程均退出0，每档显式跳过两组缺失私人PDF样本。报告 `build-baseline/hardening-final/scale-{1,1.25,1.5,2}/lasso-test-data/lasso-results.json`，汇总 `build-baseline/hardening-verification-summary.json`。随后仅将对象故障注入末项明确改为对象树最后一项，补充专项74项通过、退出0：`build-baseline/hardening-supplementary/scale-1/lasso-test-data/lasso-results.json`；产品代码未再改变。已复核100%拷贝和截图、200%截图和400×300设置窗口截图。早期红灯报告保留，不替换成最终结果。

开发机合成图片性能：100%运行3000×4000/4096×4096首次编码241/336ms，已有文件连续拷贝2–3ms；见同目录 `copy-performance.json`。这是同步操作耗时，不代表低配一体机或真实扫描图性能；缺失资源时补编码仍可能暂停界面。最终四档测试会话目录正常退出后均已清理。

隔离子进程将TEMP/TMP设为测试目录中的普通文件，实际启动报“Cannot create PDFBoard session directory”，退出-1073740791；证据 `build-baseline/hardening-temp-probe/lasso-test-data`。现有qFatal未修改，友好启动失败处理仍是正式版前独立整改项。未修改用户系统临时目录，未进行真实满盘试验。

独立候选目录 `releases/stability-copy-hardening-trial`，ZIP `releases/PDFBoard-preview15-copy-hardening-local-trial.zip`；交付以包内干净提交构建清单和 `build-baseline/hardening-delivery.json` 为准。学校试用和前一收束候选均保留。未推送、未上传COS、未创建Release、未修改线上更新源。真实一体机、长时间授课、U盘直接运行、首次获取/启动/更新安全验收仍待实测；不能据此称正式1.0全部验收完成。

## 功能收束候选（2026-10-22，未发布）

分支 `codex/stability-feature-reduction` 从 `59bd60a` 建立。关闭套索剪切/粘贴和画布相应快捷动作；复制改名“拷贝”，右下偏移12逻辑像素，独立副本、单次撤销、不读写剪贴板。图片拷贝预先创建独立UUID资源，失败不改变原选区或撤销历史；没有修改保存算法。钢笔入口及设置页关闭，旧启用配置不生效；截图固定包含批注，仅保留本页/新页插入与取消，预览显示限幅以适配640×480窗口。

产品改动只有 BoardController 的直接拷贝、ApplicationController 的课堂剪贴板动作路由及 PDFBoardInterface 界面。普通笔输入/绘制、PDF导出、保存确认、更新协议、跨页缓存和场景析构均与显示适配基线一致；没有合并套索开发分支。临时长按日志已撤掉。原学校试用EXE和ZIP哈希仍与上一节记录一致。

验证过程：图片副本最初未配套创建资源，重开测试失败，已在拷贝操作内修复。长按自动化多轮出现不同断言失败；诊断记录窗口 ActiveWindowFocusReason 失焦后手势取消，用户确认测试期间正在操作其他软件。没有修改普通笔参数或吞掉失焦事件来绕过测试。失败报告保留在 build-baseline/reduction-first、reduction-verified、reduction-recheck、reduction-trace 和 reduction-isolated-final。

最终在用户暂停桌面操作后连续复验100%、125%、150%、200%，各778项全部通过，进程均退出0；报告为 build-baseline/reduction-uninterrupted/scale-*/lasso-test-data/lasso-results.json。每次明确跳过两组缺失的私人PDF样本，不能视为覆盖这些样本。此前失焦失败记录保留；实机触摸仍待验收。测试包括混合笔迹图片拷贝、三档画布倍率偏移、撤销重做、图片持久化、三类系统剪贴板、原生输入框编辑、旧钢笔配置、截图取消/加页取消及原有课堂回归。已复核拷贝、截图和设置截图。

候选运行目录 `releases/stability-feature-reduction-trial`，ZIP `releases/PDFBoard-preview15-stability-local-trial.zip`，采用默认数据目录；包内清单记录最终干净提交。测试运行目录 `releases/stability-test-runtime` 与授课副本隔离。未推送、未上传COS、未创建Release、不改变线上发布身份。真实一体机、长时间课堂使用、U盘直接运行及完整分发安全验收仍待进行。

## preview.15 显示适配候选（2026-10-22，未发布）

以 preview.14 为基线实现更新窗口限幅、换行滚动、手指滑动和固定按钮区；主工具栏保留正常布局与单行，窄屏辅助入口按优先级收入“更多”，扩大后恢复。修正底栏内容的最小宽度约束，避免窗口先被完整工具栏撑大、导致收纳逻辑无法触发。未改变笔迹、保存或更新安装算法。

验证：主程序、更新器、诊断工具和课堂测试目标构建成功；使用 preview.14 实际运行库、隔离 PATH 与独立数据目录，在 QT_SCALE_FACTOR=1/1.25/1.5/2 下运行，四次各 701 项通过、退出 0。每次明确跳过 algebra、geometry 两组本机缺失的私人 PDF 样本，不代表完整私有字体样本集通过。新检查覆盖长日志/长路径、下载等离线状态、窄窗口按钮固定、原生 Qt 路由的合成触摸滚动、重开置顶、屏幕边框范围，以及工具栏收纳临界点往返与恢复。已复核 640 宽底栏、极窄收纳、更新文本滚动与 150% 缩放截图。报告目录 `build-baseline/preview15-final/scale-*/lasso-test-data`，汇总 `build-baseline/preview15-final/summary.json`。

交付：分支 `codex/preview15-display-adaptation`，基线提交 `8572450`，本轮代码、测试与文档尚未提交，保留此前四份文档修改。独立本机试用 `D:/PDFBoard/releases/preview15-trial/PDFBoard.exe`，数据 `D:/PDFBoard/build-baseline/preview15-trial-data`；本机试用 ZIP `releases/PDFBoard-v0.1.0-preview.15-local-trial.zip`。EXE SHA-256 `7785DA21FC98227254759DEDBD73319F46A5B15C89FEC4A1751A98ED7753D9D7`，与最终构建一致；ZIP SHA-256 `BCB4BC9E336D8C073DD4AC1D7D1E15857A17C9C1DA1A3603366D706F4FA3A354`。依赖审计 73 个二进制无未解析依赖，便携文件完整性 75 项零差异。未覆盖日常运行目录、未推送、未修改 COS 或 GitHub Release。

限制与后续：
- 真实一体机、U 盘、旧系统兼容、运行中跨屏/DPI 切换尚未实测；四档进程缩放不能替代这些验收。Windows 安全提示根因不在本轮修复范围内。
- 设置窗口溢出已按用户追加要求修复，见下方复查记录。二级工具面板仍存在固定高度/窄宽路径，截图选择窗口保留固定预览下限，需后续专项处理；加页原有边界回归保留并通过。
- 离线发布规则 8 项中 7 项通过，当前版本缺少带日期的正式发布日志一项按预期失败；候选日志保留“未发布”，正式发布前核实历史测试版 15 的发布身份是否已占用，再按不可变发布规则处理。
- 初次测试脚本误改 OpenBoard.config，实际程序读取 PDFBoard.config，未进入指定测试目录并出现异常退出；修正配置后四档最终运行通过。初次工具栏专项未触发收纳，定位并修正最小宽度约束后通过。历史私人样本缺失改为报告显式 skipped。构建日志 `build-baseline/preview15-build.log`、`preview15-test-build.log`、`preview15-incremental.log`；早期失败记录保留，不当作通过证据。

## preview.15 改动复查与设置窗口修复（2026-10-22）

对照 preview.14，产品源码改动集中于版本号、主工具栏与设置界面、更新窗口显示层；其余为测试注册、测试和文档。逐段核对 PDF 保存/关闭、设置应用与持久化、更新检查/下载/安装函数，保持一致。复查发现工具栏收纳后恢复会重新创建按钮，已补回键盘焦点、无障碍名称及按下关闭缩略图的绑定，并添加回归。

设置窗口默认 560×640 逻辑像素，按当前屏幕可用区域含边框限幅；三个标签页支持滚轮、滚动条及触摸滚动，底部按钮常驻。参数范围、默认值和保存/取消流程不变。四档缩放 1/1.25/1.5/2 的设置专项各 88 项通过，退出 0；覆盖 560×640、560×440、480×360、400×300 客户区、按钮可见、内容可达、触摸不改参数/画布撤销、保存/取消。已复核 400×300 和 200% 缩放截图。报告 `build-baseline/preview15-settings-verified/scale-*/lasso-test-data`。

最终完整课堂回归在 100% 和 200% 缩放下各 764 项通过，退出 0，每次显式跳过两组本机缺失的私人 PDF 样本；报告 `build-baseline/preview15-settings-full-final/scale-*/lasso-test-data/lasso-results.json`。覆盖普通笔、触摸、撤销、保存、设置与工具栏恢复等既有场景。

补充验证：实际运行库依赖审计 73 个二进制无未解析依赖，完整性 75 项零差异；报告 `build-baseline/preview15-settings-dependency-audit.json`。初期 400×300 测试暴露窗口最小高度和测试定位复合输入框的问题，分别压缩外层留白、按整个控件边界滚动定位后复验通过，早期失败报告保留。上节 701 项为设置改动前记录；实机和跨屏限制仍适用。

## 当前基线与新增交付要求（2026-10-22）

- 用户确认 preview.14 是相对稳定的工作基线；本轮在其上开发 preview.15，结果见上节。
- 用户反馈：此前测试版 15 的更新改动在提交时丢失；该版更新过程中曾触发 Windows 安全检测并出现软件不安全提示。此为现场反馈，尚未取得提示原文、触发程序、对应包及复现证据，不能据此认定具体检测机制或根因，也不补造该版发布记录。
- 对学校老师而言，此类安全提示几乎等同于无法使用，属于发布阻断问题；后续候选版必须验证首次获取、启动及实际更新过程。当前未修复、未复验，不声称 preview.14 不会触发同类提示。
- 新增交付要求：尽量随完整便携包提供运行依赖，减少对教室系统预装环境的依赖；支持老师直接从 U 盘运行，不要求先复制到电脑。覆盖范围和验收要求见 DECISIONS.md、RELEASING.md，目前尚未完成本轮 U 盘实测。


## preview.14 发布与本地升级验收（2026-10-19）

按用户授权发布 0.1.0-preview.14 / sequence 14。COS 更新通道已于 2026-10-19 03:22:19 UTC 发布并回读验证；GitHub master、design/warm-pixel-paper 与标签 v0.1.0-preview.14 指向发布源码 41af6e9c49edb33c3085d6d7f66f769f3095cdf4。GitHub Release 完整包及 SHA-256 文件已上传，服务端 digest 与本地一致：https://github.com/joeyz1729/PDFBoard/releases/tag/v0.1.0-preview.14 。发布归档包含 github-release.json 与 validation.json 的资产核对记录。

从干净提交重建、独立打包，候选课堂回归 649 项通过；发布规则 8 项、更新核心 23 项、下载 10 项、真实更新器进程 9 项通过，启动确认测试退出 0。依赖审计 73 个二进制无未解析依赖，完整性 75 项零差异。上一版 preview.13 ZIP SHA-256 与历史归档一致；从该包取出的旧更新器完成真实关闭/启动确认回归。

线上实际升级使用全新隔离旧包：下载 4 个变化文件共 4,144,308 字节，旧更新器退出 0，事务 healthy，新版启动确认及 installed.json 为 preview.14，全部受管文件哈希一致，测试讲义与设置保留。线上 Qt 下载/断点续传验证通过。未覆盖用户日常授课目录；真实一体机实测未做。

归档 D:/PDFBoard/build-baseline/preview14-release，主记录 validation.json，发布记录 payload/release-record.json，线上升级报告 online-upgrade-final-results.json，候选课堂报告 classroom/lasso-test-data/lasso-results.json。完整包 D:/PDFBoard/releases/PDFBoard-v0.1.0-preview.14-windows-x64.zip；ZIP SHA-256 dc8769200068dec62de3864f0dd12a0ffd68b9e10afe50f9743bf239ceb9c895；主程序 SHA-256 5F48BE6E8DBA2013725C270D22B286A69E89CFE5717D06F19BCF422E4B391677。

验证说明：首次网络专项缺少 TLS 插件，补齐发布包同源插件后通过；首次线上安装已成功，但验证脚本因新进程继承捕获管道而等待超时，改为日志文件并从全新旧包重测，取得明确退出 0。早期未稳定复现的截图新页异常保留在发布说明中，没有声称已定位根因。下面“未发布”小节均为发布前历史记录，本版已包含这些改动。

## 加页按钮板落地（2026-10-19，未发布）

按用户确认稿实现右下角四组直接点选按钮板，移除下拉框及纸张预览。标准尺寸 380×354 逻辑像素，限制于窗口与屏幕可用区域、底栏上方；矮屏只滚动选项区，关闭和添加按钮常驻。普通加页与截图添加新页共用实现；取消不新增、不粘贴，确认后按所选 A4 方向/底色/样式插入截图。

主程序和测试构建通过；最终 100% 与 150% 显示缩放各 649 项通过。覆盖 1280×768、800×600、640×480、480×320 请求窗口尺寸，边界、触摸高度、取消不改变页数/缩放及截图新页。实际截图已复核。报告：D:/PDFBoard/add-page-buttons-results/scale-1 与 scale-1.5；构建日志：add-page-buttons-final-build.log、add-page-buttons-isolated-build.log。

验证过程保留事项：早期运行有触摸预设/长按时序断言失败，发现纸张测试会留下方格偏好，显式构造旧空白测试页并在最终 100% 复验前恢复隔离配置的空白纸基线；不能据此断言已定位长按失败的根因。另有一次测试进程在截图新页附近以 0xc0000409 退出，Windows 记录模块 ucrtbase.dll；后续两次该流程通过，未稳定复现，日志 add-page-buttons-test.err / add-page-buttons-recheck.err / add-page-buttons-isolated.err。真实设备需继续验证，尚未正式发布。

独立试用 approved-b-preview/PDFBoard.exe 已更新，SHA-256：9CE500072085CEA91BEA21709F1D43631AAF616AFFD7A0454DB8FE9E3ED2B780，与构建一致。未覆盖日常运行目录，未提交/推送/发布。下方“加页仅预览”属于此前历史状态，现已落地。

## 旧纸张绘制退役（2026-10-19，未发布）

删除 UBGraphicsScene 中整套旧蓝线方格、横线、Seyes 和缩放淡出绘制；所有生成纸张统一使用 UBPaperStyle。旧模板无 paper-tone 时在模型入口转换为暖米白，复制保留新版配色；普通空白旧页与 PDF 内容保持原样。旧模板标识仅用于识别和迁移，不保留旧绘制备用路径。

主程序与测试构建成功；100% 显示缩放下 614 项全部通过，包括缺少配色字段的旧 SVG 重开/复制、25%/60%/100%/300% 背景缩放、屏幕与导出绘制一致性和原有 PDF 回归。复核迁移后横线/方格截图。报告与样图：D:/PDFBoard/retire-legacy-paper-results；构建日志：D:/PDFBoard/retire-legacy-paper-build.log、retire-legacy-paper-retest-build.log。独立试用 approved-b-preview/PDFBoard.exe 已更新，SHA-256：24C9219510B04827474462C60A9B437001901F0467EB8F954E0ECF144F25063A，与构建输出一致。未改日常运行目录、未发布；真实一体机尚待试用。

## 缩略图高度修正与加页预览（2026-10-19）

取消缩略图浮层的 560px 高度上限，按视口高度减去上下各 12px 留白自适应。100% 缩放本轮 576 项回归通过；试用目录 approved-b-preview 已更新，未修改日常版本、未发布。本轮报告 D:/PDFBoard/thumbnail-height-fix/lasso-results.json。此前 571 项与 EXE 哈希为前一版历史记录。加页按钮板仅制作交互预览，保留位置/纸张/底色/样式四组直接点选，无纸张预览图，暂未改程序的加页对话框。

## 最终预览落地（2026-10-19，未发布）

用户已批准「亚麻 · 焦陶」配色、B 像素图标和完整紧凑布局并授权改程序。本轮用批准的原始 PNG 图集实现主图标，同参考补齐二级图标；三组底栏统一浅奶油，52px 面板加 8px 底边。左侧文件/缩略图，中间原七项工具，右侧加页/整页/宽度；最小化只在文件菜单。左右边缘分别可上下翻页。缩略图改为左侧浮层，书写或操作工具关闭，与二级工具面板互斥；打开不改变视口和缩放。

Windows 主程序与测试目标构建成功。最终 100% 与 150% 显示缩放**各 571 项全部通过**，报告无跳过记录；覆盖 1280×768、1024×768、800×600、640×480 单行布局、常驻页面按钮、浮层范围、首笔不丢失、触摸与保存等。已复核实际截图；真实一体机触摸、亮度仍需现场试用。

交接：分支 `design/warm-pixel-paper`，基线 `c88c0a2`，保留之前未提交改动，本轮未提交/推送/发布。试用程序 `D:/PDFBoard/approved-b-preview/PDFBoard.exe`，数据 `D:/PDFBoard/approved-b-preview-data`；测试副本 `D:/PDFBoard/approved-b-test-runtime/PDFBoard.exe`，最终报告与截图 `D:/PDFBoard/approved-b-tests/scale-1`、`scale-1.5`。构建日志 `D:/PDFBoard/approved-ui-overlay-exclusive-build.log`；最终试用 EXE SHA-256 `52FBE2790D87D0B30D6D5F27F7A3B889CB704ED1DA3146DCBEDFC7AEDD518E8B`，与构建输出一致。未覆盖日常运行目录。

用户另要求总结图标制作方法，已安装个人 skill `warm-stationery-pixel-icons/SKILL.md`，包含批准参考图与补图说明，验证器通过；可编辑备份在 `D:/PDFBoard/design-skills/warm-stationery-pixel-icons`。不把它作为项目运行依赖。

以下为前一轮记录，不代表最终图标和布局：

## 外观改版工作（2026-10-18，未发布）

暖纸像素主题、36 个工具图标和三色 A4 纸张组合已实现；纸张颜色新增独立持久化属性，旧页保持原背景。2026-10-19 主程序与测试目标构建成功，504 项课堂回归全部通过（报告无跳过项），包含三种纸色复制、重载、PDF 导出及缩略图开关下 800/1024/1280 宽度。视觉复核为 ship；硬件触摸和一体机亮度尚未实测。设计说明见 UI-DESIGN.md。

交接：分支 `design/warm-pixel-paper`，基线 `c88c0a2`，本轮源代码、图标、测试和设计文档尚未提交；实际最终预览 `D:/PDFBoard/warm-pixel-final/PDFBoard.exe`，测试副本 `D:/PDFBoard/warm-pixel-test-runtime/PDFBoard.exe`，报告 `D:/PDFBoard/warm-pixel-tests/lasso-test-data/lasso-results.json`，构建日志 `D:/PDFBoard/tmp/rebuild-warm-layout-test.log`。构建采用本机临时 `/Z7`，见 DEVELOPMENT。未覆盖日常运行目录、未推送、未发布；下一步由用户试用视觉与实机触摸。

## 发布与试用

- 当前源码候选：`0.1.0-preview.13`，修复连续更新时启动确认文件被旧更新器占用；线上通道发布结果以 COS 清单为准。少量教师课堂试用，尚未宣称正式稳定版或全设备兼容。
- 用户已确认：原版 preview.9 在实际运行目录补齐更新器依赖后，成功自动升级到 preview.10。未经修复的原版 9 不能视为具备可靠的首次升级入口。
- 版本管理保护和接手文档纳入 preview.11 发布源码；它们不属于历史 preview.10。实际通道发布结果以 COS 清单和发布记录为准。
- 现有 COS 单通道名为 stable，但其中仍是 preview 版本。暂不增加多通道和账号体系。

## 可用能力

连续 PDF 阅读、适应整页/宽度、手动移动；普通笔/钢笔、虚实线、局部橡皮、大触点临时橡皮；套索、改色、图形控制点编辑；长按规整；矩形截题及新页粘贴；A4 空白页；手动保存和另存为批注 PDF；国内文件级更新与事务回退。功能入口概览见 README，不从旧预览指南推导当前行为。

关键约束：没有用户笔记自动保存和未保存内容恢复承诺；导出的 PDF 不保证恢复原独立笔画编辑能力；激光不保存；PDF 原内容不能当普通批注编辑。

## 证据与限制

- 既有本机课堂回归基线记录为 430 项；这是历史结果，改动后按范围重新验证并记录实际数量、跳过项和结果。
- 更新已做签名/哈希、下载异常、安装恢复和隔离进程测试；本机实际 9 → 10 已确认。不能据此承诺所有系统、磁盘故障或后续运行故障都可自动恢复。
- 希沃触摸有用户实测反馈；不同型号的触点面积、压感和系统版本仍需分别确认。当前没有完整硬件兼容矩阵。
- PDF 字体抽样和导出审计有历史报告，但私人样本不随仓库分发，缺少样本时必须注明覆盖缺口。
- Windows 打包依赖本机 OpenBoard 1.7.7 运行资源和固定工具路径，尚未实现全自动干净机器构建。现有 CMake/其他平台配置不属于验证过的 PDFBoard 发行流程。

## 未完成与后续

- preview.12 现场仍报告启动确认写入失败。根因已用 Windows 文件占用回归复现：旧更新器在每次等待的 300ms 内持续持有上一版 health.json 读句柄，阻止 QSaveFile 替换。旧实现在新增用例失败，兼容写入修复后通过。此前测试使用空事务目录，漏掉了连续升级条件。preview.13 同时修正确认写入和更新器句柄生命周期；现场仍需复测。

- preview.11 包含窄屏底部工具条单行修复；100% 与 150% 缩放下各 439 项本机回归通过，覆盖 800/1024/1280 逻辑宽度。本轮按用户授权发布到自动更新，真实低分辨率一体机待用户验收。

- 无待更新内容时，更新并重启按钮的禁用外观不够明确：用户截图已暴露，尚待核对并修正视觉状态。
- 同事手中的原版 preview.9 需要一次性升级入口修复，不能只修开发目录副本。
- 便携包依赖清单与新机搭建仍可继续自动化；更新缓存保留和旧资源清理策略尚未完善。
- 侧边白板、更复杂图形识别和额外书写手感改进仍为后续，不是本轮文档整理的实施范围。

维护此页时删除已解决的待办并写明相应版本；不要无限追加逐轮聊天记录。
