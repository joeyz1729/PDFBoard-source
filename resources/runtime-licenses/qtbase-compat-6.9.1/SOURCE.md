# 本轮重建的 QtBase 6.9.1

仅适用于兼容构建配置。使用未修改的 Qt 官方源码和上游 `QT_WIN_SERVER_2016_COMPAT` 条件分支，动态链接。Release/shared、OpenGL dynamic、OpenSSL runtime、Vulkan/Zstandard enabled。MSVC 19.44.35229，Windows SDK 10.0.26100.0。

源码：https://download.qt.io/archive/qt/6.9/6.9.1/submodules/qtbase-everywhere-src-6.9.1.tar.xz

SHA256: 40CAEDBF83CC9A1959610830563565889878BC95F115868BBF545D1914ACF28E

Zstandard 1.5.7 静态链接，源码：https://github.com/facebook/zstd/archive/refs/tags/v1.5.7.tar.gz

SHA256: 37D7284556B20954E56E1CA85B80226768902E2EDABD3B649E9E72C0C9012EE3

Vulkan-Headers 1.3.296 编译头文件：https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/v1.3.296.tar.gz

SHA256: E204E0B3C19F622D197DF945737F5DB913D6621830999B8578D34E80A7C90585

LICENSES 与 thirdparty-texts 保留上游许可原文；upstream-attributions.json 是源码自带声明索引，包含可选组件，不声称全部编入。完整源码可由上述固定归档取得。构建参数及依赖组合见对应 PDFBoard 源码的 docs/COMPAT-BUILD.md。

其他同版本 Qt 模块仍来自原运行库，它们的既有来源核查状态不因本轮 QtBase 重建而变为完成。根目录 STATUS.json 的其余待核对项保留。
