# 对应源码与构建材料

PDFBoard 是 OpenBoard 的修改版本，源码采用根目录LICENSE/COPYRIGHT所述许可。
实际产品源码提交见 `build-manifest.json` 的 `SourceCommit`；不能把包名或版本号当成提交号。
本轮交付另有独立的 `PDFBoard-v1.0.0-license-candidate-source.zip`，与候选一起交给维护者。
对外提供二进制时，应同时提供相应源码取得方式；当前尚未授权公开推送或发布，不能声称新的公开Release已存在。

## 本地源码交付内容

- PDFBoard：从候选所记干净Git提交导出的源码、许可及构建脚本。
- OpenBoard-ThirdParty：实际使用的QuaZip源码、编译配置、头文件和本地差异记录；不把编译缓存或开发机路径写进分发包。
- Poppler：23.01.0原始源码压缩包，以及vcpkg 23.1.0#4 port与补丁。
  port树为`0c07d1b54b7ce6cd8a4ce8ba9da7cf9f3ae2af70`，六个文件与本地构建元数据校验一致。
  源码压缩包SHA512为`18649364dc407080941b7c4010c0f26c1ce825d9ec49ff8e9ef298c62afb8d5bb77cea6a5cd1a74615190f433c265613dba42a6b7fdd80c2b5f00d372a31d21d`。

## 上游来源与未完成边界

- Qt 6.9.1：[官方源码目录](https://download.qt.io/archive/qt/6.9/6.9.1/submodules/)，包含qtbase、qtdeclarative、qt5compat、qtimageformats、qtmultimedia、qtpositioning、qtsvg、qttranslations、qtwebchannel、qtwebengine。
- 当前运行库继承自OpenBoard Windows包，Qt版本为6.9.1，Chromium版本为130.0.6723.192，安全补丁版本136.0.7103.114（从实际库导出接口读取）。
- 本机SDK与当前运行库不是同一构建。上游原始配置、补丁和完整依赖源码集合尚未取得；官方同版本源码链接与SDK声明不能独立证明已提供该定制构建的完整对应源码。
- double-conversion的精确修订也待上游确认，不用参考许可目录中的版本反推实际DLL版本。
- 其他原文的固定版本来源见licenses/runtime/sources.json；资源原始来源见各自版权文件。

这份源码材料包**不是完整上游运行库可复现构建包**。公开发布前须补完上述来源确认；不得以“有源码链接”替代这项检查。
