# 兼容构建配置

所有路径由维护者提供；不要修改原 SDK、原第三方目录或教师包。工具链、源码归档和 SHA256 见 [验证记录](WIN10-COMPATIBILITY.md)。以下为当前实测配置，示例变量应指向独立目录。

## QtBase

在 MSVC x64 开发命令环境中，将 CMake 和 Ninja 放入本次进程 PATH。先从官方 Zstandard 1.5.7 源码生成静态库：

```bat
cmake -S "%ZSTD_SOURCE%\build\cmake" -B "%ZSTD_BUILD%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="%ZSTD_INSTALL%" -DZSTD_BUILD_PROGRAMS=OFF -DZSTD_BUILD_TESTS=OFF -DZSTD_BUILD_SHARED=OFF -DZSTD_BUILD_STATIC=ON -DZSTD_BUILD_CONTRIB=OFF -DZSTD_MULTITHREAD_SUPPORT=OFF
cmake --build "%ZSTD_BUILD%" --parallel 4
cmake --install "%ZSTD_BUILD%"
```

在独立、空的 QtBase 构建目录执行（每步检查退出码后再继续）：

```bat
call "%QTBASE_SOURCE%\configure.bat" -prefix "%QTBASE_INSTALL%" -release -opensource -confirm-license -nomake tests -nomake examples -opengl dynamic -openssl-runtime -feature-vulkan -feature-zstd -- "-DCMAKE_CXX_FLAGS=/DQT_WIN_SERVER_2016_COMPAT" "-Dzstd_DIR=%ZSTD_INSTALL%/lib/cmake/zstd" "-DVulkan_INCLUDE_DIR=%VULKAN_HEADERS%/include" "-DOPENSSL_ROOT_DIR=%OPENSSL_HEADERS%"
cmake --build . --parallel 8
cmake --install .
```

对应版本：QtBase 6.9.1、Vulkan-Headers 1.3.296、OpenSSL 编译目录 3.0.15。不得省略 Zstandard：保留的 QtWebChannel 依赖它的资源特性导出。无需自研 Qt 补丁。

将原 Qt 6.9.1 MSVC SDK 复制到新目录，再用整个 `QTBASE_INSTALL` 覆盖该副本；`bin/qt.conf` 中 `[Paths] Prefix=..`，核对 `qmake -query QT_INSTALL_PREFIX` 指向副本。其他 Qt 模块保持同版本。运行库另从准确候选包复制到新目录，将新 QtBase `bin/*.dll` 放入根目录，`plugins` 子目录 DLL 放入相同插件子目录。保留资源和上游许可；不要把 SDK 工具和库整目录放进教师包。

## 应用构建

第三方源码从记录中的固定提交导出到独立目录，不能共用旧 QuaZip 对象。构建配置为本机 JSON，不加入教师包；字段如下：

| 字段 | 含义 |
|---|---|
| SchemaVersion / Name | `1` / `qt691-win10-1607` |
| QtVersion | `6.9.1` |
| QtRoot | 合并后的独立 SDK |
| VcVars | `vcvars64.bat` 完整路径 |
| ThirdPartyRoot | 独立第三方树，含 libs.pri |
| OutputRoot | 独立、首次为空的输出目录 |
| RuntimeSource | 已覆盖新 QtBase 的候选运行库副本 |
| CompilerRuntime / Redistributable | 同工具链 VC143 x64 DLL 目录 / 微软签名安装包 |
| RuntimeManifest | 新 QtBase DLL 相对路径及 SHA256、来源、版本、编译参数的 JSON |
| CompatibilityTarget | Windows 10 x64 build 14393+ and Windows 11 x64 |

```powershell
./scripts/build-with-profile.ps1 -Profile <profile.json> -Target All
./scripts/stage-windows.ps1 -BuildProfile <profile.json> -Destination <new-directory> -UseDefaultDataDirectory
./scripts/run-hardening-tests.ps1 -BuildProfile <profile.json> -RuntimeSource <new-directory> -Run compatibility -Scale 1
```

`All` 构建应用、更新器、平台探针和测试程序。配置哈希绑定输出目录，禁止不同配置复用对象文件。构建记录绑定输入指纹、提交和 EXE 哈希；构建过程中源文件改变会失败。候选交付必须先提交再重建，打包增加 `-ReleaseCandidate`；不能把测试阶段脏源码构建标成干净提交。

旧 `build-windows.cmd` / `build-tests.cmd` 入口保留原 SDK 行为，不适用于本轮兼容包。前台输入测试串行运行；四档缩放、实际便携库、旧系统与真实一体机是不同验证项。
