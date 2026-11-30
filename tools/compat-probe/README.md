# 旧 Windows 加载探针（开发测试专用）

不依赖 Qt，不打开课堂窗口，不扫描讲义，不加入教师分发包。用于 Qt 自身不能启动时取得 Windows 加载错误。

```powershell
# 参数必须指向已有编译环境及新的隔离输出目录
cmd /c tools\compat-probe\build.cmd D:\.tools\VSBuildTools\VC\Auxiliary\Build\vcvars64.bat D:\PDFBoard\build-baseline\win10-compat\build\probe-new

# 以实际候选运行库测试；不能把成功加载当成 GUI/输入/网络验收
.\CompatLoaderProbe.exe C:\Compat\candidate\PDFBoard Qt6Core.dll
.\CompatLoaderProbe.exe C:\Compat\candidate\PDFBoard platforms\qwindows.dll

# 在构建机提取整个便携包的系统接口需求，输出目录必须不存在
python tools/compat-probe/collect-imports.py <候选目录> --dumpbin <dumpbin.exe> --output <新证据目录>

# 将 system-imports.txt 随只读测试材料送入目标系统，核对该系统实际导出
.\CompatLoaderProbe.exe --system-exports C:\Compat\system-imports.txt
```

加载模式退出 0 表示本次 DLL 能由系统加载；1 表示加载失败，保留 `LOAD_ERROR` 和系统原始错误消息；2 表示参数无效；3/4 表示探针自身无法取得系统版本或设置搜索路径。

接口模式退出 0 表示清单中命名接口均存在；1 表示缺失；2 表示输入无效。`inventory.json` 保留每项的引用者，另列未核对的序号导入和非 x64 二进制。动态 `GetProcAddress` 查询不在静态清单中；延迟导入即使缺失也未必阻止启动，需要根据实际调用路径区分。

本工具使用静态 C++ 运行库，仍须在最低系统实际运行。测试前留存探针 EXE 哈希；宿主机上的成功不代表旧系统成功。正常搜索限制在目标 DLL 目录、显式运行库目录和 Windows 系统默认目录，不使用开发 Qt PATH 来补依赖。

虚拟机安装脚本、磁盘、镜像和下载资料仅放在忽略的 `build-baseline/win10-compat/` 下。安装答案文件含清空虚拟磁盘指令，绝不能在物理机或已有用户虚拟磁盘上运行；当前启动器仅挂载本轮新建 qcow2 磁盘、官方 ISO 和只读测试光盘，且无网卡。

## 课堂与产品探针

`guest-classroom.ps1` 使用只读光盘上的 candidate.zip（完整便携目录的平铺 ZIP）、PDFBoardTests.exe、hardening-test-support.ps1；可选 VmDisplay.exe、QtCompatProbe.exe。每次创建独立报告和运行库，数据目录以 lasso-test-data 结尾。实际缩放以平台探针 DPR 为准，环境倍率不等于系统显示百分比。

`guest-product.ps1` 只在 PB-COMPAT-* 隔离虚拟机运行。光盘需 candidate.zip、其完整本地签名 manifest.json、匹配的 FakeApp.exe 和 hardening-test-support.ps1；**不放签名私钥**。脚本先验证真实产品启动、正常关闭和会话清理，再用实际更新器将测试替身替换为清单中的真实产品，验证完整签名文件、healthy 启动确认、正常关闭及无关文件保留。该旧程序是测试替身，不能写成 preview.14 自动升级成功。测试全程无网络。StartupAndCloseMs 含等待和关闭，仅为运行记录，不是纯启动性能基准。

Windows PowerShell 5.1 通过 `-File` 读取含中文的脚本时，将光盘上的 PS1 保存为 UTF-8 BOM；程序配置仍按测试辅助工具使用 UTF-8 无 BOM。光盘制作工具与运行结果放在独立证据目录，不加入教师包。

旧系统虚拟显卡的 200% 课堂回归实测约 280 秒，超过通用测试辅助工具的 240 秒上限。VM 脚本单独采用 600 秒预算（`-TimeoutMs` 可指定 60000～900000 毫秒并写入报告），不修改通用宿主脚本、产品定时器或用例断言。保留超时报告；缺少有效报告仍判失败。

实际产品关闭探针必须处理保存确认：只对本次隔离 EXE 的 PID、精确标题“关闭 PDFBoard”以及唯一可用的“不保存”按钮调用 UIAutomation。Qt 的 owned dialog 位于主窗口的辅助功能子树内，不能只查桌面直接子项。只关闭新建空白测试文档，遇到歧义或其他提示即失败。安装夹具预建正常下载流程会创建的 `.pdfboard-update` 目录；真实更新器日志、退出码、两次关闭确认和会话清理均保留。取得安装后的独立进程时须先持有 Handle，不能把拿不到退出码视为正常退出。
