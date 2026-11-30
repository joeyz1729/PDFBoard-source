# 架构与代码导航

PDFBoard 是 OpenBoard 1.7.7 的修改版本，不是独立重写。使用 C++17、Qt 6.9.1 Widgets 和共享的场景、文档、PDF 引擎。当前交付入口为 Windows qmake 构建。上游 web、desktop、podcast 等模块仍有代码或链接依赖，不能仅因课堂界面没显示就直接删除。

## 模块地图

| 责任 | 主要入口 | 修改时关注 |
|---|---|---|
| 启动、关闭、生命周期 | `src/core/main.cpp`、`UBApplication.cpp` | 单实例、更新恢复、保存取消、退出顺序 |
| 课堂 UI 与设置 | `src/gui/UBPDFBoardInterface.cpp`、`UBPDFBoardTheme.h` | 菜单、浮层、设置、导出目标、触摸命中 |
| 视口输入与文档控制 | `src/board/UBBoardView.cpp`、`UBBoardController.cpp` | 触摸/鼠标/笔、坐标转换、浏览与绘制互斥 |
| 笔迹与选区 | `src/domain/UBGraphicsScene.cpp`、`UBGraphicsStroke.cpp` | 几何、压力、擦除、图层、撤销和重做 |
| 长按识别与形状编辑 | `src/board/UBHoldShape.h`、`src/domain/UBEditableShape.h` | 识别与控制点、缩放中心、保持比例 |
| PDF 输入与输出 | `src/adaptors/UBImportPDF.cpp`、`UBExportFullPDF.cpp`、`src/pdf/XPDFRenderer.cpp` | 中文映射、合并与栅格回退、保留原文档 |
| 数据与会话资源 | `src/core/UBSettings.cpp`、`UBPersistenceManager.cpp`、`UBPersistenceWorker.cpp` | 用户路径、内部临时持久化、退出清理 |
| 自动更新 | `src/update/`、`updater/main.cpp` | 下载校验、退出交接、启动确认和回退 |

名称以实际文件为准，类名中的 OpenBoard/UB 不表示应批量重命名。

## 关键流程

**输入与笔迹：** 视口接收输入 → 判断工具、触摸浏览/擦除等模式 → 屏幕坐标转换到页面场景 → 生成或编辑笔迹 → 场景显示和撤销记录。浮层必须先正确接收自身事件，不能把按钮触摸交给画布。当前钢笔入口和设置页关闭，底层实现仅保留兼容；普通笔基线与其参数隔离。长按识别不能丢失所需的输入轨迹。

**PDF 与保存：** 导入器创建文档页，PDF 渲染器提供页面背景；用户笔迹和图片位于场景中。保存从课堂界面进入完整 PDF 导出器，先生成临时输出并检查，再替换用户选择的目标。遇到原 PDF 结构问题可能需要修复临时副本或提示图像回退，不能把“文件生成成功”当作“文字与矢量完整保留”。

**数据：** 画布会话复用上游文档/持久化设施，内部有临时文件不等于提供用户自动保存。工具参数由设置文件保留，用户讲义由手动 PDF 保存保留；数据路径可通过 App/DataDirectory 覆盖。二次开发时不要混淆设置持久化、会话缓存和用户文档保存。

**更新：** `UBUpdateController` 后台获取签名清单、比较文件哈希并下载变化文件；用户请求安装后，正常保存确认与关闭路径调用 `prepareClose()` 启动独立更新器。更新器等待父进程退出，安装前校验、备份变化文件、记录事务，然后启动带探测标记的新版。新版确认启动后提交事务；失败按状态恢复。细节和失败边界见 [更新说明](UPDATE-PDFBOARD.md)。

## 资源、构建与扩展

- `OpenBoard.pro` 汇总各模块 `.pri`；`PDFBoardTests.pro` 复用应用对象并替换主入口。测试程序与普通程序必须放在不同运行目录。
- `resources/pdfboard` 放主题图标及来源说明；`resources/poppler-data` 为中文等字符映射；Windows 应用图标/资源位于 `resources/win`。
- `version.txt` 仍服务上游兼容信息；产品发布身份在 `src/core/UBPDFBoardVersion.h`，不得把两者混为一套版本。
- 增加设置时参考现有设置面板、持久化、恢复默认和输入序列生效边界；增加工具时同时检查选择、撤销、导出和触摸，不只新增按钮。
- 当前没有承诺稳定的外部插件 API。二次开发按源码模块扩展，使用测试保护行为；不要把上游遗留 API 当作已支持的产品接口。

## 发布材料边界

`site/` 与材料生成工具只服务网站和离线说明，不进入课堂输入、保存或更新引擎。网页版本数据来自 site/release.json；它是经过核对的产物展示信息，不是源码版本头或 COS 通道的替代来源。
