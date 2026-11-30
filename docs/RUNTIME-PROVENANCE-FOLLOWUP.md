# Qt 与 double-conversion 来源追查

核对日期：2026-10-23。基线 `4367da9`，分支 `codex/1.0-license-materials`。本轮只查资料并记录，不修改源码、DLL、候选包或线上内容。

## 结论

QtWebEngine 的源码加补丁指纹已匹配到公开 vcpkg 历史配方；完整编译配置、Qt其他模块的配方及第三方清单仍需原构建者提供。double-conversion 的实际版本尚未确认，但已核实五个上游版本的许可文本一致；应区分版本追溯不足与缺少许可声明，不能仅因版本不明就断言不可分发。

## Qt：已定位到哪里

三个目标DLL与本地保留的原OpenBoard 1.7.7运行库逐一SHA256相同。QtCore与double-conversion的PDB路径都包含`C:\Qt\<port>\x64-windows-rel`，QtWebEngine另有源码路径`here-src-6-228bf7d69e.clean`。

按 [vcpkg源码解压函数](https://github.com/microsoft/vcpkg/blob/master/scripts/cmake/vcpkg_extract_source_archive.cmake) 的规则，将源码压缩包SHA512与有序补丁SHA512拼接，再计算SHA512并取前10位，得到：

| qtwebengine配方 | 计算指纹 | 与DLL内路径一致 |
|---|---|---|
| 6.9.1#0 | 228bf7d69e | 是 |
| 6.9.1#1 | 228bf7d69e | 是 |
| 6.9.1#2 | 375e909064 | 否 |
| 6.9.1#3 | c4ef39823b | 否 |

#0与#1补丁集合相同，不能据此二选一。#1树为`45f1164b10dc967d15b3b956834f57e319d7b34e`，#0树为`20af3e13a13986979309806ed3db5dd9f6926757`。采集时逐个核对补丁Git blob身份，避免文本传输改变换行后误算。

这比版本字符串更强，但不是整个构建复现证明：无法排除解压后的额外修改，也未确定features、overlay、其他Qt模块版本及全量依赖。因此不能宣称Qt来源全部闭合。

上游维护者在 [2026-10-09的回复](https://github.com/OpenBoard-org/OpenBoard/issues/1546#issuecomment-6076013195) 中说明旧Wiki过时并建议用vcpkg构建Qt/WebEngine。该回复支持调查方向，并未明确确认1.7.7的完整构建配置。当前公开发布附件没有单独的Windows依赖构建材料包。

## double-conversion：纠正此前过严的表述

[上游LICENSE](https://github.com/google/double-conversion/blob/v3.3.1/LICENSE) 要求二进制分发附版权、许可条件及免责声明，不要求仅因二进制分发就交付源码。它与Qt的对应源码问题应分开处理。

本轮核对v3.1.5、v3.2.0、v3.2.1、v3.3.0、v3.3.1，LICENSE字节完全相同，SHA256为`4af93c12062c58058378de2397dc1c92bbff9ddfb1d583a01c84127557ce97ca`。当前候选的参考目录已包含该文本。仍不能据此把实际DLL写成3.3.1，或排除定制构建的额外声明。

**精确版本保留为来源追溯待办；它本身不等于已发现许可违规，也不单独推导必须更换DLL。** 原候选STATUS是当时审核未完成的记录，不覆盖旧包改写历史结论。

## 下一步与用户需要做什么

首选向OpenBoard的Windows构建维护者取得以下现有文件，通常无需对方重新编译：

- 当时的vcpkg提交/baseline、安装命令或manifest、triplet、features、overlay ports及额外补丁。
- `installed/vcpkg/status`、`share/qtbase`、`share/qtwebengine`和`share/double-conversion`中的copyright、`vcpkg.spdx.json`、`vcpkg_abi_info.txt`。
- Qt的configure摘要/CMakeCache、WebEngine的args.gn，以及可提供的对应源码地址。

这些文件需要筛除开发者私有路径或凭据，不索取账号、令牌或整台机器备份。用户不需要安装其他软件，也不需要让老师测试许可证。只有实际联系上游需要用户授权；本轮未发送消息。下面提供可直接复用的询问草稿。

若上游无法提供，替代方案是从明确源码、配方和许可证重新构建运行库，再在全新候选上完整回归。这个方案会改变DLL，成本和功能风险高于补资料，不在本轮擅自执行；不能只从SDK复制几个DLL混用。

## 上游询问草稿（未发送）

Subject: Windows 1.7.7 Qt runtime build provenance and third-party notices

Hello, we are preparing the notices and corresponding-source materials for a Windows application derived from OpenBoard. Could you share the vcpkg baseline/commit, install manifest or command, features, triplet and any overlay ports used for the Windows OpenBoard 1.7.7 runtime?

The bundled Qt is 6.9.1. QtWebEngineCore contains the source path `here-src-6-228bf7d69e.clean`, which matches the source-and-patch hash of the public qtwebengine 6.9.1#0/#1 recipes. We have not inferred the full build configuration from this match.

The installed package metadata (`vcpkg/status`, and copyright, SPDX/ABI files under `share/qtbase`, `share/qtwebengine`, `share/double-conversion`), any extra patches, and a corresponding-source location would be especially helpful. The exact version of the standalone double-conversion.dll is also unclear.

For reference, our unchanged DLL SHA256 values are:
- Qt6Core.dll: `46389661c369144421d9cf68fa8dd1164cfbc6a818ce1dabec0a45655032490c`
- Qt6WebEngineCore.dll: `ee135711526c01f082525445ba5ae37b1612e884232f06c4e1368e998ca3906e`
- double-conversion.dll: `286b332d70e61bf737292a236fb844aec3e208afd1a9ead3aa74c6a4b3f92694`

Please omit any credentials or private machine data. Thank you.

## 本地证据

`build-baseline/runtime-provenance-followup-20261023/`：`binary-provenance.json`、`ports.json`、`patchset-match.json`、`double-conversion-licenses.json`及参考port文件。网络读取均为公开只读请求。本轮没有发布操作或产品测试；既有候选哈希不变。

## 后续补充：三个主要Qt模块源码已取得

同日继续核对现有Qt DLL内的源码路径，得到以下补充结果：

| 模块 | 文件内指纹 | 匹配的公开配方 |
|---|---|---|
| qtbase（由Qt6Widgets.dll取得） | 103ebd12e9 | 6.9.1#0/#1/#2，Windows补丁集合相同 |
| qtdeclarative（由Qt6Quick.dll取得） | 64fcc28293 | 6.9.1#0 |
| qtwebengine | 228bf7d69e | 6.9.1#0/#1 |

已下载官方6.9.1的三个原始源码压缩包，分别核对Qt官方Metalink发布的SHA256和历史vcpkg配方的SHA512，全部一致。只匹配源码加补丁集合，不把相同补丁集合推导为唯一配方修订，也不推断未知构建选项。

独立补充包：`releases/PDFBoard-qt-source-evidence-20261023.zip`，759334149字节，SHA256 `BA80946DC676533EAF1BD9C76B4D993545C8AB6BD72381F6EE1A811CA3D4BE10`。包含原始源码压缩包、参考配方及补丁、vcpkg许可和核对证据；无EXE/DLL。它不是老师安装包，也不是已经确认完整的运行库对应源码包。

证据增加：`expanded-ports.json`、`expanded-matches.json`、`qt-source-paths.json`、`qt-source-downloads.json`、`qtwebengine-source-retry.json`、`supplement-delivery.json`。下载失败和解析失败记录保留；最终校验通过的三个源码包才进入补充包。官方Metalink只公布SHA256，缺少SHA512不表示哈希冲突；下载完整文件后才进行双哈希核对。

上游询问可缩小为：**请确认原Windows运行库的安装manifest/features、其余Qt模块来源，以及是否有配方以外的修改；若有，请提供对应材料。** 现阶段不必要求上游重新编译，也不要求逐字节重现DLL。公开询问尚未获得单独发送授权，草稿未发送。
