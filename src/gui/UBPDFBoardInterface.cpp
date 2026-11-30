#include "domain/UBPaperStyle.h"
#include <QTabWidget>
#include <QButtonGroup>
#include <QScrollArea>
#include <QScreen>
#include <QWindow>
#include <QScroller>
// SPDX-License-Identifier: GPL-3.0-only
#include "UBPDFBoardInterface.h"
#include <QScopeGuard>
#include "domain/UBAnnotationColorCommand.h"
#include "UBPDFBoardTheme.h"
#include "UBMainWindow.h"
#include "UBStylusPalette.h"
#include "board/UBBoardController.h"
#include "board/UBBoardPaletteManager.h"
#include "board/UBDrawingController.h"
#include "core/UBApplication.h"
#include "core/UBApplicationController.h"
#include "core/UBDocumentManager.h"
#include "core/UBSettings.h"
#include "core/UBPDFBoardVersion.h"
#include "core/UBPersistenceManager.h"
#include "document/UBDocumentController.h"
#include "document/UBDocumentProxy.h"
#include "domain/UBGraphicsScene.h"
#include "domain/UBItem.h"
#include "adaptors/UBExportDocument.h"
#include "adaptors/UBExportFullPDF.h"
#include <QCryptographicHash>
#include <QFileDialog>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QSaveFile>
#include <QScopedValueRollback>
#include <QSettings>
#include "update/UBUpdateController.h"
#include <QTemporaryDir>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QActionGroup>
#include <functional>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QComboBox>
#include <QColorDialog>
#include <QPainter>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QClipboard>
#include <QPushButton>
#include <QWidgetAction>
#include "board/UBBoardView.h"
#include "document/UBDocument.h"

namespace {
class SettingsDialog final : public QDialog {
public:
    explicit SettingsDialog(QWidget* parent):QDialog(parent) { resize(560,640); }
protected:
    void showEvent(QShowEvent* event) override {
        QDialog::showEvent(event);
        if(!mConnected && windowHandle()) {
            mConnected=true;
            connect(windowHandle(),&QWindow::screenChanged,this,[this]{watchScreen();fitToScreen();});
            watchScreen();
        }
        fitToScreen();
        QTimer::singleShot(0,this,[this]{fitToScreen();});
    }
    bool event(QEvent* event) override {
        const bool result=QDialog::event(event);
        if(event->type()==QEvent::DevicePixelRatioChange)QTimer::singleShot(0,this,[this]{fitToScreen();});
        return result;
    }
private:
    void watchScreen() {
        disconnect(mGeometryConnection);disconnect(mDpiConnection);
        if(screen()) {
            mGeometryConnection=connect(screen(),&QScreen::availableGeometryChanged,this,[this]{fitToScreen();});
            mDpiConnection=connect(screen(),&QScreen::logicalDotsPerInchChanged,this,[this]{fitToScreen();});
        }
    }
    void fitToScreen() {
        if(!screen() || mFitting)return;
        mFitting=true;
        const QRect available=screen()->availableGeometry().adjusted(12,12,-12,-12);
        const QSize frame=frameGeometry().size()-size();
        // A bounded fixed client size prevents Qt height-for-width recalculation
        // from growing the top-level dialog when its wrapped labels reflow.
        setFixedSize(QSize(560,640).boundedTo(QSize(qMax(1,available.width()-frame.width()),qMax(1,available.height()-frame.height()))));
        move(available.center()-QPoint(frameGeometry().width()/2,frameGeometry().height()/2));
        mFitting=false;
    }
    bool mConnected=false,mFitting=false;
    QMetaObject::Connection mGeometryConnection,mDpiConnection;
};

int optionsGroup(int tool) {
    if(tool==UBStylusTool::Pen || tool==UBStylusTool::Line || tool==UBStylusTool::Marker)return 1;
    if(tool==UBStylusTool::Eraser)return 2;
    if(tool==UBStylusTool::Selector)return 3;
    return 0;
}
}

bool UBPDFBoardInterface::enabled()
{
    return !QCoreApplication::arguments().contains("--classic-ui");
}

UBPDFBoardInterface::UBPDFBoardInterface(UBMainWindow* window) : QObject(window), mWindow(window)
{
    setObjectName("pdfBoardInterface");
    // Do not cascade the legacy OpenBoard stylesheet into the classroom UI.
    qApp->setStyleSheet(PDFBoardTheme::controls());
    QPalette themePalette=qApp->palette();
    themePalette.setColor(QPalette::Window,QColor("#faf9f5"));themePalette.setColor(QPalette::WindowText,QColor("#141413"));
    themePalette.setColor(QPalette::Base,QColor("#faf9f5"));themePalette.setColor(QPalette::Text,QColor("#141413"));
    themePalette.setColor(QPalette::Button,QColor("#f0eee6"));themePalette.setColor(QPalette::ButtonText,QColor("#141413"));
    themePalette.setColor(QPalette::Highlight,QColor("#d97757"));themePalette.setColor(QPalette::HighlightedText,QColor("#141413"));
    qApp->setPalette(themePalette);
    const QIcon applicationIcon(":/win/PDFBoard.ico");
    qApp->setWindowIcon(applicationIcon);window->setWindowIcon(applicationIcon);
    mSettings = new QSettings(UBSettings::userDataDirectory() + "/PDFBoardInterface.ini", QSettings::IniFormat, this);
    // Remove the upstream Ctrl+S snap shortcut; saving is explicit in the file menu.
    window->actionSnap->setShortcut(QKeySequence());
    window->actionCut->setShortcuts(QList<QKeySequence>());
    window->actionPaste->setShortcuts(QList<QKeySequence>());
    window->actionCut->setEnabled(false);
    window->actionPaste->setEnabled(false);
    window->actionCut->setVisible(false);
    window->actionPaste->setVisible(false);
    window->actionCopy->setText(QStringLiteral("拷贝"));
    UBSettings::settings()->exportBackgroundGrid->set(true);
    mToolbar = new QToolBar(QStringLiteral("授课工具"), window);
    mToolbar->setObjectName("pdfBoardToolbar");
    mToolbar->setMovable(false);
    mToolbar->setIconSize(QSize(24,24));
    mToolbar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    mToolbar->setStyleSheet(PDFBoardTheme::toolbar());
    PDFBoardTheme::elevate(mToolbar);
    auto makeBar = [window](const QString& name) {
        auto bar = new QToolBar(window);
        bar->setObjectName(name);
        bar->setMovable(false);
        bar->setFloatable(false);
        bar->setIconSize(QSize(24,24));
        bar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        bar->setStyleSheet(PDFBoardTheme::toolbar());
        PDFBoardTheme::elevate(bar);
        bar->setSizePolicy(QSizePolicy::Maximum,QSizePolicy::Fixed);
        return bar;
    };
    mFileToolbar = makeBar("pdfBoardFileTools");
    mPageToolbar = makeBar("pdfBoardPageTools");
    auto fileButton = new QToolButton(mFileToolbar);
    fileButton->setText(QStringLiteral("文件"));
    fileButton->setIcon(PDFBoardTheme::icon("folder"));
    fileButton->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    fileButton->setAccessibleName(QStringLiteral("文件菜单"));
    fileButton->setPopupMode(QToolButton::InstantPopup);
    auto fileMenu = new QMenu(fileButton);
    fileMenu->setObjectName("pdfBoardFileMenu");
    fileMenu->setStyleSheet(PDFBoardTheme::controls());
    fileButton->setMenu(fileMenu);
    mFileToolbar->addWidget(fileButton);
    auto open = fileMenu->addAction(QStringLiteral("打开 PDF…"), this, [this] { openFile(); });
    open->setShortcut(QKeySequence::Open);
    mWindow->addAction(open);
    mRecent = fileMenu->addMenu(QStringLiteral("最近文件"));
    connect(mRecent, &QMenu::aboutToShow, this, [this] { refreshRecent(); });
    auto savePdf = fileMenu->addAction(QStringLiteral("保存批注文件…"), this, [this] { exportPdf(); });
    savePdf->setObjectName("saveAnnotatedPdf");
    mWindow->addAction(savePdf);
    auto saveAs=fileMenu->addAction(QStringLiteral("批注文件另存为…"),this,[this]{exportPdf(true);});
    saveAs->setObjectName("saveAnnotatedPdfAs");
    auto capture=fileMenu->addAction(PDFBoardTheme::icon("photo"),QStringLiteral("截取页面区域…"),this,[this]{
        auto drawing=UBDrawingController::drawingController();
        if(drawing->stylusTool()!=UBStylusTool::Capture)mCapturePreviousTool=drawing->stylusTool();
        drawing->setStylusTool(UBStylusTool::Capture);
    });capture->setObjectName("capturePageRegion");
    connect(UBApplication::boardController->controlView(),&UBBoardView::classroomCaptureFinished,this,&UBPDFBoardInterface::finishRectCapture,Qt::QueuedConnection);
    fileMenu->addSeparator();
    auto about=fileMenu->addAction(QStringLiteral("关于 PDFBoard"), this, [this] {
        QMessageBox::about(mWindow, "PDFBoard", QStringLiteral("PDFBoard " PDFBOARD_VERSION "\n基于 OpenBoard 1.7.7\n遵循原项目 GNU GPL v3 及 OpenSSL 链接例外。\n保存方式：仅手动保存批注 PDF，退出后不恢复未保存内容。"));
    });
    fileMenu->addAction(QStringLiteral("触摸诊断…"), this, [this] {
        QMessageBox::information(mWindow,QStringLiteral("触摸诊断"),UBApplication::boardController->controlView()->touchDiagnostic());
    });
    if(!mSettings->value("PalmThresholdV2",false).toBool()) {
        mSettings->setValue("PalmThreshold",20.);mSettings->setValue("PalmThresholdV2",true);
    }
    mPalmEraserAction = fileMenu->addAction(QStringLiteral("触摸大橡皮"));
    mPalmEraserAction->setObjectName("palmEraserEnabled");
    mPalmEraserAction->setCheckable(true);
    connect(mPalmEraserAction, &QAction::triggered, this, [this](bool enabled) {
        mSettings->setValue("PalmEraserOptIn", enabled);
        applyClassroomSettings();
    });
    applyClassroomSettings();
    auto settings=fileMenu->addAction(QStringLiteral("设置…"),this,[this]{showSettings();});
    settings->setObjectName("classroomSettings");

    fileMenu->addSeparator();
    auto minimize=fileMenu->addAction(QStringLiteral("最小化"),mWindow,&QWidget::showMinimized);minimize->setObjectName("minimizePDFBoard");
    minimize->setIcon(PDFBoardTheme::icon("minimize"));

    fileMenu->addAction(QStringLiteral("退出"), window->actionQuit, &QAction::trigger);
    const QList<QPair<QAction*, QString>> icons = {
        {window->actionSelector,"lasso"}, {window->actionPen,"pencil"},
        {window->actionEraser,"eraser"}, {window->actionPointer,"laser"},
        {window->actionUndo,"arrow-back-up"}, {window->actionRedo,"arrow-forward-up"},
        {window->actionBack,"chevron-up"}, {window->actionForward,"chevron-down"},
        {window->actionMarker,"highlight"}, {window->actionLine,"square"}, {window->actionHand,"hand-stop"}};
    for (const auto& item : icons) item.first->setIcon(PDFBoardTheme::icon(item.second, item.first==window->actionHand || item.first==window->actionSelector || item.first==window->actionPen || item.first==window->actionEraser || item.first==window->actionPointer || item.first==window->actionUndo || item.first==window->actionRedo));
    const QList<QPair<QAction*, QString>> tools = {
        {window->actionHand, QStringLiteral("移动")},
        {window->actionSelector, QStringLiteral("套索")}, {window->actionPen, QStringLiteral("画笔")},
        {window->actionEraser, QStringLiteral("橡皮")}, {window->actionPointer, QStringLiteral("激光")}};
    window->actionHand->setToolTip(QStringLiteral("拖动页面；切换画笔后继续书写"));
    window->actionLine->setText(QStringLiteral("图形"));
    for (const auto& tool : tools) { tool.first->setText(tool.second); tool.first->setToolTip(tool.second); tool.first->setWhatsThis(QString()); mToolbar->addAction(tool.first); }
    mToolbar->addSeparator();
    mOptions = new QToolBar(QStringLiteral("当前工具预设"), window);
    mOptions->setObjectName("pdfBoardToolOptions");
    mOptions->setMovable(false);
    mOptions->setFixedHeight(72);
    mOptions->setSizePolicy(QSizePolicy::Maximum,QSizePolicy::Fixed);
    mOptions->setIconSize(QSize(24,24));
    mOptions->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    mOptions->setStyleSheet(PDFBoardTheme::toolbar());
    PDFBoardTheme::elevate(mOptions);
    mToolLabel = new QLabel(mOptions);
    mToolLabel->setMinimumWidth(0);
    mOptions->addWidget(mToolLabel);
    mCaptureCancel=mOptions->addAction(QStringLiteral("取消截图"),this,[this]{finishRectCapture(false);});
    mCaptureCancel->setObjectName("cancelRectangleCapture");
    mPresetEditor = new QMenu(mOptions);
    mPresetEditor->setObjectName("inkPresetEditor");
    mPresetEditor->setStyleSheet(PDFBoardTheme::controls());
    auto presetGroup = new QActionGroup(this);
    for (int i = 0; i < 3; ++i) {
        auto action = mOptions->addAction(QStringLiteral("预设 %1").arg(i + 1));
        action->setObjectName(QString("inkPreset%1").arg(i));
        action->setCheckable(true); presetGroup->addAction(action);
        action->setToolTip(QStringLiteral("线型 %1：再次点击修改粗细和虚实").arg(i+1));
        if(auto button=qobject_cast<QToolButton*>(mOptions->widgetForAction(action))) { button->setToolButtonStyle(Qt::ToolButtonIconOnly); button->setIconSize(QSize(48,28)); }
        mPresetActions << action; mInkOptions << action;
        connect(action, &QAction::triggered, this, [this, i] {
            const bool marker = UBDrawingController::drawingController()->stylusTool() == UBStylusTool::Marker;
            const bool alreadySelected = mSettings->value(marker ? "MarkerPreset" : "PenPreset",0).toInt()==i;
            mSettings->setValue(marker ? "MarkerPreset" : "PenPreset", i);
            mSettings->sync(); loadInkPreset();
            if (alreadySelected) {
                auto button=mOptions->widgetForAction(mPresetActions[i]);
                mPresetEditor->popup(button->mapToGlobal(QPoint(0,-mPresetEditor->sizeHint().height())));
            }
        });
    }
    mInkOptions << mOptions->addSeparator();
    auto colorGroup = new QActionGroup(this);
    const QList<QColor> palette = {QColor("#202020"),QColor("#e53935"),QColor("#168039"),QColor("#1565c0"),QColor("#ffca28"),QColor("#fb8c00")};
    const QStringList names = {QStringLiteral("黑色"),QStringLiteral("红色"),QStringLiteral("绿色"),QStringLiteral("蓝色"),QStringLiteral("黄色"),QStringLiteral("橙色")};
    for (int i=0;i<palette.size();++i) {
        const auto color=palette[i];
        QPixmap swatch(36,36); swatch.fill(Qt::transparent);
        QPainter painter(&swatch); painter.setRenderHint(QPainter::Antialiasing); painter.setPen(Qt::NoPen); painter.setBrush(color); painter.drawRect(5,5,26,26); painter.end();
        auto action=mOptions->addAction(QIcon(swatch),names[i]);
        action->setObjectName("inkColor_"+color.name().mid(1)); action->setData(color.name());
        action->setCheckable(true); colorGroup->addAction(action);
        mColorActions << action; mInkOptions << action;
        if(auto button=qobject_cast<QToolButton*>(mOptions->widgetForAction(action))) button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        connect(action,&QAction::triggered,this,[this,color] { mInkColor=color; saveInkPreset(); });
    }
    mColorAction=mOptions->addAction(QStringLiteral("＋")); mColorAction->setToolTip(QStringLiteral("更多颜色")); mInkOptions << mColorAction;
    connect(mColorAction,&QAction::triggered,this,[this] {
        QColorDialog dialog(mInkColor,mWindow); dialog.setWindowTitle(QStringLiteral("画笔颜色"));
        dialog.setOption(QColorDialog::DontUseNativeDialog); dialog.setStyleSheet(PDFBoardTheme::controls());
        if(dialog.exec()!=QDialog::Accepted)return;
        const auto color=dialog.selectedColor();
        if(color.isValid()) { mInkColor=color; saveInkPreset(); }
    });
    auto editor = new QWidget(mPresetEditor);
    auto editorLayout = new QFormLayout(editor);
    mInkWidth = new QDoubleSpinBox(editor); mInkWidth->setObjectName("inkWidth");
    mInkWidth->setRange(0.5,60); mInkWidth->setSingleStep(0.5); mInkWidth->setDecimals(1); mInkWidth->setMinimumHeight(44);
    mInkStyle = new QComboBox(editor); mInkStyle->setObjectName("inkStyle");
    mInkStyle->addItems({QStringLiteral("实线"),QStringLiteral("虚线")}); PDFBoardTheme::polishCombo(mInkStyle); mInkStyle->setMinimumHeight(44);
    editorLayout->addRow(QStringLiteral("粗细"),mInkWidth); editorLayout->addRow(QStringLiteral("线型"),mInkStyle);
    auto editorAction=new QWidgetAction(mPresetEditor); editorAction->setDefaultWidget(editor); mPresetEditor->addAction(editorAction);
    connect(mInkWidth,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this] { saveInkPreset(); });
    connect(mInkStyle,qOverload<int>(&QComboBox::currentIndexChanged),this,[this] { saveInkPreset(); });
    mShape = new QComboBox(mOptions); mShape->setObjectName("inkShape");
    mShape->addItems({QStringLiteral("直线"), QStringLiteral("矩形"), QStringLiteral("圆"), QStringLiteral("椭圆"), QStringLiteral("自由书写／曲线")});
    PDFBoardTheme::polishCombo(mShape);
    mShape->setMinimumHeight(44); mShape->setMinimumWidth(150);
    mShape->setToolTip(QStringLiteral("自由书写或拖动绘制规则图形，共用当前线型和颜色"));
    mShapeAction = mOptions->addWidget(mShape);
    mOptions->insertAction(mPresetActions.first(),mShapeAction);
    connect(mShape, qOverload<int>(&QComboBox::currentIndexChanged), this, [](int index) {
        auto drawing=UBDrawingController::drawingController();
        if (index==4) drawing->setStylusTool(UBStylusTool::Pen);
        else { drawing->classroomShape=index; drawing->setStylusTool(UBStylusTool::Line); }
    });
    UBDrawingController::drawingController()->classroomFountain = false;
    const QStringList shapeIcons = {"line","square","circle","oval","scribble"};
    for (int i=0; i<shapeIcons.size(); ++i) mShape->setItemIcon(i, PDFBoardTheme::icon(shapeIcons[i]));
    mShape->setAccessibleName(QStringLiteral("书写与图形"));
    auto eraserGroup = new QActionGroup(this);
    for (int i = 0; i < 3; ++i) {
        auto action = mOptions->addAction(QStringList{QStringLiteral("小橡皮"), QStringLiteral("中橡皮"), QStringLiteral("大橡皮")}[i]);
        QPixmap preview(32,32); preview.fill(Qt::transparent);
        QPainter painter(&preview); painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(QColor("#625e56"),1.5)); painter.setBrush(QColor("#eadfce"));
        const qreal radius = 4 + i*4; painter.drawRect(QRectF(16-radius,16-radius,2*radius,2*radius)); painter.end();
        action->setIcon(QIcon(preview));
        action->setCheckable(true);
        eraserGroup->addAction(action);
        mEraserOptions.append(action);
        connect(action, &QAction::triggered, this, [this, i] {
            UBDrawingController::drawingController()->setEraserWidthIndex(i);
            updateToolOptions();
        });
    }
    mClearPageAction = mOptions->addAction(PDFBoardTheme::icon("trash"), QStringLiteral("清除本页批注"), this, [] {
        UBApplication::boardController->clearSceneAnnotation();
        UBApplication::boardController->activeScene()->updateSelectionFrame();
    });
    mClearPageAction->setObjectName("clearPageAnnotations");
    if(auto button=mOptions->widgetForAction(mClearPageAction)) button->setProperty("danger",true);
    mClearPageAction->setToolTip(QStringLiteral("清除当前页的笔迹、荧光笔和图形；保留原 PDF 和图片，可撤销"));
    connect(UBDrawingController::drawingController(), &UBDrawingController::eraserWidthIndexChanged,this,[this](int){updateToolOptions();});
    connect(UBDrawingController::drawingController(), &UBDrawingController::stylusToolChanged,
            this, [this] { updateToolOptions(); });
    mSelectionOptions.append(mOptions->addAction(QStringLiteral("拷贝"), this, [] { UBApplication::boardController->duplicateSelection(); }));
    mSelectionOptions.append(mOptions->addAction(QStringLiteral("删除"), this, [] {
        auto scene = UBApplication::boardController->activeScene();
        const auto selected = scene->selectedItems();
        if (selected.isEmpty()) return;
        UBApplication::undoStack->beginMacro(QStringLiteral("删除选区"));
        for (auto item : selected)
            if (auto editable = dynamic_cast<UBGraphicsItem*>(item)) editable->remove();
        UBApplication::undoStack->endMacro();
        scene->updateSelectionFrame();
    }));
    mSelectionOptions.append(mOptions->addAction(QStringLiteral("重新圈选"), this, [] {
        auto scene = UBApplication::boardController->activeScene();
        scene->deselectAllItems();
        scene->updateSelectionFrame();
    }));
    const QStringList selectionIcons = {"copy","trash","lasso"};
    for (int i=0; i<mSelectionOptions.size(); ++i) mSelectionOptions[i]->setIcon(PDFBoardTheme::icon(selectionIcons[i]));
    for(int i=0;i<mColorActions.size();++i) {
        auto source=mColorActions[i];const QColor color(source->data().toString());
        auto action=mOptions->addAction(source->icon(),source->text());
        action->setObjectName("selectionColor_"+color.name().mid(1));action->setData(color.name());action->setCheckable(true);
        mSelectionOptions.append(action);mSelectionColors.append(action);
        if(auto button=qobject_cast<QToolButton*>(mOptions->widgetForAction(action)))button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        connect(action,&QAction::triggered,this,[this,color]{
            auto command=new UBAnnotationColorCommand(UBApplication::boardController->activeScene(),color);
            if(command->empty())delete command;else UBApplication::undoStack->push(command);
            updateSelectionOptions();
        });
    }
    connect(UBApplication::undoStack,&QUndoStack::indexChanged,this,[this]{updateSelectionOptions();});
    mKeepAspect=mOptions->addAction(QStringLiteral("保持比例"));mKeepAspect->setObjectName("shapeKeepAspect");mKeepAspect->setCheckable(true);
    connect(mKeepAspect,&QAction::triggered,this,[this](bool checked){
        const auto items=UBApplication::boardController->activeScene()->selectedItems();
        if(items.size()==1)items.first()->setData(UBEditableShape::AspectKey,checked);
    });

    mOptions->addSeparator();
    mPinOptions=mOptions->addAction(PDFBoardTheme::icon("pin"),QStringLiteral("固定面板"));
    mPinOptions->setObjectName("pinToolOptions");mPinOptions->setCheckable(true);mPinOptions->setChecked(false);
    mPinOptions->setToolTip(QStringLiteral("固定展开：书写时仍保留面板"));
    if(auto button=qobject_cast<QToolButton*>(mOptions->widgetForAction(mPinOptions)))button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    mToolbar->addAction(window->actionUndo);
    mToolbar->addAction(window->actionRedo);
    auto newPage = mPageToolbar->addAction(QStringLiteral("加页"), this, [this] { showInsertPageDialog(); });
    newPage->setIcon(PDFBoardTheme::icon("file-plus"));

    newPage->setObjectName("insertClassroomPage");

    auto fit = mPageToolbar->addAction(PDFBoardTheme::icon("maximize"), QStringLiteral("整页"), this, [] { UBApplication::boardController->zoomRestore(); });
    fit->setObjectName("fitPage");
    fit->setToolTip(QStringLiteral("适应页面：完整显示当前页"));
    connect(UBApplication::boardController, &UBBoardController::zoomChanged, this, [fit](qreal zoom) {
        fit->setToolTip(QStringLiteral("适应页面（当前倍率 %1%）").arg(qRound(zoom*100)));
    });
    auto fitWidth=mPageToolbar->addAction(PDFBoardTheme::icon("fit-width"),QStringLiteral("宽度"),this,[]{UBApplication::boardController->zoomToWidth();});
    fitWidth->setObjectName("fitWidth");fitWidth->setToolTip(QStringLiteral("适应宽度：铺满页面宽度，上下滚动阅读"));

    auto pages = mFileToolbar->addAction(PDFBoardTheme::icon("layout-sidebar"), QStringLiteral("缩略图"));
    pages->setCheckable(true);
    mPagesAction = pages;
    mPageActions={newPage,fit,fitWidth};
    auto more=new QToolButton(mPageToolbar);
    more->setObjectName("classroomMoreButton");more->setText(QStringLiteral("更多"));
    more->setIcon(PDFBoardTheme::icon("chevron-up"));
    more->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    more->setPopupMode(QToolButton::InstantPopup);
    mOverflowMenu=new QMenu(more);mOverflowMenu->setObjectName("classroomOverflowMenu");
    mOverflowMenu->setStyleSheet(PDFBoardTheme::controls());more->setMenu(mOverflowMenu);
    mOverflowAction=mPageToolbar->addWidget(more);mOverflowAction->setVisible(false);
    connect(mOverflowMenu,&QMenu::aboutToShow,this,[this]{dismissThumbnails();mOptionsOpen=false;refreshToolOptionsVisibility();});
    pages->setObjectName("togglePageThumbnails");
    pages->setChecked(false);
    UBApplication::boardController->paletteManager()->leftPalette()->assignParent(mWindow);

    connect(pages, &QAction::toggled, this, [this](bool visible) {
        if(visible){mOptionsOpen=false;refreshToolOptionsVisibility();}

        auto panel = UBApplication::boardController->paletteManager()->leftPalette();
        if (visible) panel->showTabWidget(0);
        panel->setVisible(visible);
        positionPageControls();
        if(visible)panel->raise();
        QTimer::singleShot(0,this,[this]{positionToolOptions();});
    });
    connect(UBApplication::boardController, &UBBoardController::activeSceneChanged, this, [this] { updatePage(); observeSelection(); });
    connect(UBApplication::applicationController, &UBApplicationController::mainModeChanged, this, [this] { hideLegacyUi(); });
    window->boardToolBar->installEventFilter(this);
    UBApplication::boardController->paletteManager()->stylusPalette()->installEventFilter(this);
    for(int side=0;side<2;++side) {
        auto pager=new QWidget(mWindow);pager->setObjectName(side?"rightPageNavigation":"leftPageNavigation");
        pager->setAttribute(Qt::WA_StyledBackground);
        pager->setStyleSheet("QWidget#leftPageNavigation, QWidget#rightPageNavigation { background:#f0eee6; border:1px solid #aaa397; } QToolButton { background:transparent; border:0; padding:0; } QToolButton:hover { background:#f1e4d2; } QLabel { color:#68645b; font-size:11px; }");
        auto layout=new QVBoxLayout(pager);layout->setContentsMargins(1,1,1,1);layout->setSpacing(0);
        auto back=new QToolButton(pager);back->setDefaultAction(window->actionBack);back->setFixedSize(44,44);back->setIconSize(QSize(26,26));back->setAccessibleName(QStringLiteral("上一页"));
        auto label=new QLabel(pager);label->setAlignment(Qt::AlignCenter);label->setFixedHeight(34);mPageLabels.append(label);
        auto next=new QToolButton(pager);next->setDefaultAction(window->actionForward);next->setFixedSize(44,44);next->setIconSize(QSize(26,26));next->setAccessibleName(QStringLiteral("下一页"));
        layout->addWidget(back);layout->addWidget(label);layout->addWidget(next);pager->setFixedSize(46,124);mSidePagers.append(pager);
        connect(back,&QToolButton::pressed,this,&UBPDFBoardInterface::dismissThumbnails);
        connect(next,&QToolButton::pressed,this,&UBPDFBoardInterface::dismissThumbnails);
    }
    mPageLabel=mPageLabels.first();
    connect(fileMenu,&QMenu::aboutToShow,this,&UBPDFBoardInterface::dismissThumbnails);
    open->setIcon(PDFBoardTheme::icon("folder"));savePdf->setIcon(PDFBoardTheme::icon("save"));saveAs->setIcon(PDFBoardTheme::icon("save-as"));settings->setIcon(PDFBoardTheme::icon("settings"));
    positionToolbar(Qt::BottomToolBarArea);
    auto viewport=UBApplication::boardController->controlView()->viewport();
    // Keep touch-ignored controls outside the touch-accepting canvas ancestry.
    mOptions->setParent(mWindow);
    mOptions->setFloatable(false);
    viewport->installEventFilter(this);
    for(const auto& tool:tools) {
        auto button=qobject_cast<QToolButton*>(mToolbar->widgetForAction(tool.first));
        connect(button,&QToolButton::pressed,this,[this,button]{
            button->setProperty("optionsGroupBeforePress",optionsGroup(UBDrawingController::drawingController()->stylusTool()));
            button->setProperty("optionsVisibleBeforePress",mOptions->isVisible());
        });
        connect(button,&QToolButton::clicked,this,[this,button]{
            const int group=optionsGroup(UBDrawingController::drawingController()->stylusTool());
            mOptionsOpen=group!=0 && (group!=button->property("optionsGroupBeforePress").toInt() || !button->property("optionsVisibleBeforePress").toBool());
            refreshToolOptionsVisibility();
        });
    }
    observeSelection();
    for (auto bar : {mToolbar,mOptions,mFileToolbar,mPageToolbar}) {
        for(auto action:bar->actions())
            if(action!=mPagesAction)connect(action,&QAction::triggered,this,&UBPDFBoardInterface::dismissThumbnails);
        for (auto button : bar->findChildren<QToolButton*>()) {
            if (button->defaultAction()) button->setAccessibleName(button->defaultAction()->text());
            if(button->defaultAction()!=mPagesAction)connect(button,&QToolButton::pressed,this,&UBPDFBoardInterface::dismissThumbnails,Qt::UniqueConnection);
            button->setFocusPolicy(Qt::StrongFocus);
        }
    }
    hideLegacyUi();
    updateToolOptions();
    updatePage();
    mOptionsOpen=false;refreshToolOptionsVisibility();
    new UBUpdateController(mWindow,mSettings);
}

bool UBPDFBoardInterface::eventFilter(QObject* object, QEvent* event)
{
    if(UBApplication::isClosing || !UBApplication::boardController)
        return QObject::eventFilter(object,event);
    if(object==UBApplication::boardController->controlView()->viewport()) {
        if(event->type()==QEvent::Resize || event->type()==QEvent::Show)positionToolOptions();
        if(event->type()==QEvent::Wheel)dismissThumbnails();
        if(event->type()==QEvent::MouseButtonPress || event->type()==QEvent::TabletPress || event->type()==QEvent::TouchBegin) {
            dismissThumbnails();
            mCanvasInputActive=true;
            if(!mPinOptions->isChecked()){mOptionsOpen=false;refreshToolOptionsVisibility();}
        }
        if(event->type()==QEvent::MouseButtonRelease || event->type()==QEvent::TabletRelease || event->type()==QEvent::TouchEnd || event->type()==QEvent::TouchCancel)
            QTimer::singleShot(0,this,[this]{
                mCanvasInputActive=false;
                if(optionsGroup(UBDrawingController::drawingController()->stylusTool())==3 && !UBApplication::boardController->activeScene()->selectedItems().isEmpty()){
                    mOptionsOpen=true;refreshToolOptionsVisibility();
                }
            });
        return false; // The same initial input must continue to the canvas.
    }
    if (object == mWindow) {
        if(event->type()==QEvent::Resize || event->type()==QEvent::FontChange || event->type()==QEvent::StyleChange || event->type()==QEvent::DevicePixelRatioChange) updateDockLayout();
        return QObject::eventFilter(object,event);
    }
    if (event->type() == QEvent::Show)
        if (auto widget = qobject_cast<QWidget*>(object)) QTimer::singleShot(0, widget, &QWidget::hide);
    return QObject::eventFilter(object, event);
}

void UBPDFBoardInterface::hideLegacyUi()
{
    mWindow->boardToolBar->hide();
    mWindow->webToolBar->hide();
    mWindow->documentToolBar->hide();
    auto palettes = UBApplication::boardController->paletteManager();
    palettes->stylusPalette()->hide();
    palettes->rightPalette()->setVisible(false);
    palettes->leftPalette()->setBackgroundBrush(QBrush(QColor("#f0eee6")));
    if (mPagesAction) palettes->leftPalette()->setVisible(mPagesAction->isChecked());
    mDock->show();
    mToolbar->show();
    updateToolOptions();
}

void UBPDFBoardInterface::updateToolOptions()
{
    const int tool = UBDrawingController::drawingController()->stylusTool();
    const int group=optionsGroup(tool);
    if(group!=mOptionsGroup){
        mOptionsGroup=group;
        mOptionsOpen=!mCanvasInputActive && (group==1 || group==2);
    }
    mCaptureCancel->setVisible(tool==UBStylusTool::Capture);
    mPinOptions->setVisible(tool!=UBStylusTool::Capture);
    const bool ink = tool == UBStylusTool::Pen || tool == UBStylusTool::Marker || tool == UBStylusTool::Line;
    mShapeAction->setVisible(tool == UBStylusTool::Pen || tool == UBStylusTool::Line);
    {
        QSignalBlocker blocker(mShape);
        mShape->setCurrentIndex(tool == UBStylusTool::Line ? UBDrawingController::drawingController()->classroomShape : 4);
    }
    if (tool == UBStylusTool::Line) mWindow->actionPen->setChecked(true);
    if (ink) loadInkPreset();
    const bool eraser = tool == UBStylusTool::Eraser;
    const bool selection = tool == UBStylusTool::Selector;
    mClearPageAction->setVisible(eraser);
    for (auto action : mSelectionOptions) action->setVisible(selection);
    updateSelectionOptions();
    // These are wrapper widget actions; keep the upstream shared actions available.
    for (auto action : mInkOptions) action->setVisible(ink);
    for (int i = 0; i < mEraserOptions.size(); ++i) {
        mEraserOptions[i]->setVisible(eraser);
        mEraserOptions[i]->setChecked(i == UBSettings::settings()->eraserWidthIndex());
    }
    mToolLabel->setText(tool == UBStylusTool::Pointer ? QStringLiteral("按住保持 · 松开淡出") :
        tool == UBStylusTool::Capture ? QStringLiteral("拖动框选截图区域 · Esc 取消") : tool == UBStylusTool::Hand ? QStringLiteral("拖动浏览页面 · 双指移动或缩放") : QString());
    for(auto action:mOptions->actions())
        if(mOptions->widgetForAction(action)==mToolLabel)action->setVisible(!mToolLabel->text().isEmpty());
    refreshToolOptionsVisibility();
}

QString UBPDFBoardInterface::inkPresetKey() const
{
    const bool marker = UBDrawingController::drawingController()->stylusTool() == UBStylusTool::Marker;
    const int index = qBound(0, mSettings->value(marker ? "MarkerPreset" : "PenPreset", 0).toInt(), 2);
    return QString("Ink/%1/%2/").arg(marker ? "Marker" : "Pen").arg(index);
}

void UBPDFBoardInterface::loadInkPreset()
{
    QScopedValueRollback<bool> loading(mLoadingPreset, true);
    const bool marker = UBDrawingController::drawingController()->stylusTool() == UBStylusTool::Marker;
    const int current = qBound(0, mSettings->value(marker ? "MarkerPreset" : "PenPreset", 0).toInt(), 2);
    const QString colorKey=marker ? "Ink/Marker/Color" : "Ink/Pen/Color";
    if (!mSettings->contains(colorKey)) mSettings->setValue(colorKey,mSettings->value(inkPresetKey()+"Color",marker ? "#ffca28" : "#202020"));
    mInkColor=QColor(mSettings->value(colorKey).toString());
    if(!mInkColor.isValid()) mInkColor=Qt::black;
    for(auto action:mColorActions) action->setChecked(action->data().toString()==mInkColor.name());
    for (int i=0; i<3; ++i) {
        const QString key = QString("Ink/%1/%2/").arg(marker ? "Marker" : "Pen").arg(i);
        const qreal width = qBound(0.5, mSettings->value(key+"Width", marker ? 12.+6*i : (i==0?3.5:i==2?5.:4.)).toDouble(), 60.);
        const bool dashed = mSettings->value(key+"Dashed",i==1).toBool();
        QPixmap icon(48,28); icon.fill(Qt::transparent);
        QPainter painter(&icon); painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(QColor("#141413"),qMin(width,8.),dashed ? Qt::DashLine : Qt::SolidLine,Qt::RoundCap));
        painter.drawLine(4,14,44,14); painter.end();
        mPresetActions[i]->setIcon(QIcon(icon)); mPresetActions[i]->setChecked(i==current);
        if (i==current) {
            mInkWidth->setValue(width); mInkStyle->setCurrentIndex(dashed ? 1 : 0);
            auto inkColor = mInkColor; if (marker) inkColor.setAlphaF(0.35);
            UBDrawingController::drawingController()->setClassroomInk(marker,inkColor,width,dashed);

        }
    }
}

void UBPDFBoardInterface::saveInkPreset()
{
    if (mLoadingPreset) return;
    const auto key = inkPresetKey();
    const bool marker=UBDrawingController::drawingController()->stylusTool()==UBStylusTool::Marker;
    mSettings->setValue(marker ? "Ink/Marker/Color" : "Ink/Pen/Color",mInkColor.name());
    mSettings->setValue(key+"Width",mInkWidth->value());
    mSettings->setValue(key+"Dashed",mInkStyle->currentIndex()==1);
    mSettings->sync(); loadInkPreset();
}

void UBPDFBoardInterface::positionToolbar(int area)
{
    for(auto bar:{mToolbar,mFileToolbar,mPageToolbar}) {
        bar->setFixedHeight(52);bar->setIconSize(QSize(30,30));
        bar->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
        for(auto button:bar->findChildren<QToolButton*>())button->setIconSize(QSize(30,30));
    }
    area = Qt::BottomToolBarArea;
    mDock = new QToolBar(mWindow);
    mDock->setObjectName("pdfBoardDock");
    mDock->setMovable(false);mDock->setFloatable(false);
    mDock->setStyleSheet("QToolBar#pdfBoardDock { background: #d3cec2; border: 0; spacing: 0; padding: 0; }");
    // The full row must not impose its minimum width on the main window before
    // the resize handler has a chance to move auxiliary actions into More.
    class DockContent : public QWidget {
    public:
        using QWidget::QWidget;
        QSize minimumSizeHint() const override { return QSize(0,60); }
    };
    auto content = new DockContent(mDock);
    content->setObjectName("pdfBoardDockContent");
    content->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    auto stack = new QVBoxLayout(content);
    stack->setSizeConstraint(QLayout::SetNoConstraint);
    stack->setContentsMargins(8,0,8,8);stack->setSpacing(0);

    auto row = new QGridLayout;
    mDockRow = row;
    row->setContentsMargins(0,0,0,0);row->setHorizontalSpacing(8);row->setVerticalSpacing(0);
    row->setColumnStretch(0,1);row->setColumnStretch(2,1);
    row->addWidget(mFileToolbar,0,0,Qt::AlignLeft | Qt::AlignBottom);
    row->addWidget(mToolbar,0,1,Qt::AlignHCenter | Qt::AlignBottom);
    row->addWidget(mPageToolbar,0,2,Qt::AlignRight | Qt::AlignBottom);
    stack->addLayout(row);
    mDock->addWidget(content);
    mWindow->addToolBar(Qt::BottomToolBarArea,mDock);
    mSettings->setValue("ToolbarArea",area);
    mWindow->installEventFilter(this);
    updateDockLayout();
}

void UBPDFBoardInterface::updateDockLayout()
{
    if(!mDockRow || mUpdatingDock)return;
    mUpdatingDock=true;
    mDock->setFixedHeight(60);
    if(auto content=mDock->findChild<QWidget*>("pdfBoardDockContent"))content->setFixedHeight(60);
    // Measure the full arrangement every time, rather than the previously collapsed
    // state. Shared actions retain their checked/enabled state inside the menu.
    mOverflowMenu->clear();mOverflowAction->setVisible(false);
    if(!mFileToolbar->actions().contains(mPagesAction))mFileToolbar->addAction(mPagesAction);
    for(auto action:mPageActions) {
        mPageToolbar->removeAction(action);
        mPageToolbar->insertAction(mOverflowAction,action);
    }
    auto requiredWidth=[this]{
        int result=16+16; // outer margins and the two gaps between groups
        for(auto bar:{mFileToolbar,mToolbar,mPageToolbar}) {
            bar->ensurePolished();bar->layout()->invalidate();bar->layout()->activate();
            result+=bar->sizeHint().width();
        }
        return result;
    };
    const int available=mWindow->contentsRect().width()-mDock->contentsMargins().left()-mDock->contentsMargins().right();
    if(requiredWidth()>available) {
        mOverflowAction->setVisible(true);
        for(auto action:{mPageActions[1],mPageActions[2]}) {
            mPageToolbar->removeAction(action);mOverflowMenu->addAction(action);
        }
        if(requiredWidth()>available){mFileToolbar->removeAction(mPagesAction);mOverflowMenu->addAction(mPagesAction);}
        if(requiredWidth()>available){mPageToolbar->removeAction(mPageActions[0]);mOverflowMenu->addAction(mPageActions[0]);}
    }
    mDockRow->invalidate();mDockRow->activate();
    // Returning an action from the menu recreates its QToolBar button.
    for(auto bar:{mFileToolbar,mPageToolbar})for(auto button:bar->findChildren<QToolButton*>()) {
        button->setFocusPolicy(Qt::StrongFocus);
        if(button->defaultAction())button->setAccessibleName(button->defaultAction()->text());
        if(button->defaultAction()!=mPagesAction)
            connect(button,&QToolButton::pressed,this,&UBPDFBoardInterface::dismissThumbnails,Qt::UniqueConnection);
    }
    mUpdatingDock=false;
    positionPageControls();
}

void UBPDFBoardInterface::dismissThumbnails()
{
    if(mPagesAction && mPagesAction->isChecked())mPagesAction->setChecked(false);
}

void UBPDFBoardInterface::positionPageControls()
{
    auto viewport=UBApplication::boardController->controlView()->viewport();
    for(int side=0;side<mSidePagers.size();++side) {
        auto pager=mSidePagers[side];
        pager->move(viewport->mapTo(mWindow,QPoint(side?viewport->width()-pager->width()-6:6,qMax(0,(viewport->height()-pager->height())/2))));
        pager->show();pager->raise();
    }
    auto panel=UBApplication::boardController->paletteManager()->leftPalette();
    if(panel->isVisible())panel->raise();
}

void UBPDFBoardInterface::positionToolOptions()
{
    positionPageControls();
    auto viewport=UBApplication::boardController->controlView()->viewport();
    if(mOptions->parentWidget()!=mWindow)return;
    // A sibling overlay: ignored button touches may synthesize mouse clicks, never ink.
    int left=12;
    const int available=qMax(0,viewport->width()-left-12);
    const bool compactOptions=available<900;
    if(compactOptions!=mCompactOptions) {
        mCompactOptions=compactOptions;
        mOptions->setStyleSheet(PDFBoardTheme::toolbar()+(compactOptions?QStringLiteral(
            "QToolBar#pdfBoardToolOptions { spacing: 1px; padding: 4px; }"
            "QToolBar#pdfBoardToolOptions QToolButton { min-width: 34px; }"
            "QToolBar#pdfBoardToolOptions QComboBox { padding-left: 6px; padding-right: 24px; }"
            "QToolBar#pdfBoardToolOptions QComboBox::drop-down { width: 22px; }"):QString()));
        mShape->setMinimumWidth(compactOptions?128:150);
        mShape->setMaximumWidth(compactOptions?128:QWIDGETSIZE_MAX);
        for(auto action:mPresetActions)
            if(auto button=qobject_cast<QToolButton*>(mOptions->widgetForAction(action)))
                button->setIconSize(QSize(compactOptions?36:48,28));
    }
    const int width=qMin(mOptions->sizeHint().width(),available);
    mOptions->resize(width,72);
    mOptions->move(viewport->mapTo(mWindow,QPoint(left+(available-width)/2,qMax(0,viewport->height()-mOptions->height()-12))));
    mOptions->raise();
}

void UBPDFBoardInterface::refreshToolOptionsVisibility()
{
    const int group=optionsGroup(UBDrawingController::drawingController()->stylusTool());
    const bool selected=group==3 && !UBApplication::boardController->activeScene()->selectedItems().isEmpty();
    mOptions->setVisible(UBDrawingController::drawingController()->stylusTool()==UBStylusTool::Capture || (mOptionsOpen && (group==1 || group==2 || selected)));
    positionToolOptions();
    // QAction visibility can defer the toolbar's size-hint recalculation until the next event loop.
    QTimer::singleShot(0,this,[this]{positionToolOptions();});
}

void UBPDFBoardInterface::observeSelection()
{
    disconnect(mSelectionConnection);
    auto scene=UBApplication::boardController->activeScene();
    mSelectionConnection=connect(scene.get(),&QGraphicsScene::selectionChanged,this,[this]{
        updateSelectionOptions();
        if(optionsGroup(UBDrawingController::drawingController()->stylusTool())==3){
            mOptionsOpen=!UBApplication::boardController->activeScene()->selectedItems().isEmpty();
            refreshToolOptionsVisibility();
        }
    });
    refreshToolOptionsVisibility();
}

void UBPDFBoardInterface::updateSelectionOptions()
{
    if(!mKeepAspect)return;
    const auto selected=UBApplication::boardController->activeScene()->selectedItems();QPainterPath path;QPen pen;
    QColor common;bool hasInk=false,mixed=false;
    std::function<void(QGraphicsItem*)> inspect=[&](QGraphicsItem* item){
        if(auto ink=dynamic_cast<UBGraphicsPolygonItem*>(item)){auto c=ink->color();c.setAlpha(255);if(hasInk && c!=common)mixed=true;else common=c;hasInk=true;}
        for(auto child:item->childItems())inspect(child);
    };
    for(auto item:selected)inspect(item);
    for(auto action:mSelectionColors){QSignalBlocker block(action);action->setChecked(hasInk && !mixed && action->data().toString()==common.name());action->setEnabled(hasInk);}
    const bool ellipse=UBDrawingController::drawingController()->stylusTool()==UBStylusTool::Selector && selected.size()==1
        && UBEditableShape::read(selected.first(),path,pen) && UBEditableShape::kind(path)==UBEditableShape::Ellipse;
    mKeepAspect->setVisible(ellipse);
    if(ellipse){QSignalBlocker block(mKeepAspect);mKeepAspect->setChecked(UBEditableShape::keepAspect(selected.first(),selected.first()->sceneTransform().map(path)));}
}

QString UBPDFBoardInterface::documentKey() const
{
    auto doc = UBApplication::boardController->selectedDocument();
    return doc ? QString::fromLatin1(QCryptographicHash::hash(doc->persistencePath().toUtf8(), QCryptographicHash::Sha256).toHex()) : QString();
}

void UBPDFBoardInterface::updatePage()
{
    auto board = UBApplication::boardController;
    auto doc = board->selectedDocument();
    if (doc) {
        for(auto label:mPageLabels)label->setText(QString("%1\n%2").arg(board->activeSceneIndex() + 1).arg(doc->pageCount()));
        mWindow->setWindowTitle("PDFBoard — " + doc->name());
    }
}

void UBPDFBoardInterface::rememberFile(const QString& path)
{
    auto recent = mSettings->value("RecentFiles").toStringList();
    recent.removeAll(path);
    recent.prepend(path);
    while (recent.size() > 10) recent.removeLast();
    mSettings->setValue("RecentFiles", recent);
    mSettings->sync();
}

void UBPDFBoardInterface::refreshRecent()
{
    mRecent->clear();
    for (const auto& path : mSettings->value("RecentFiles").toStringList()) {
        if (QFileInfo(path).suffix().compare("pdf", Qt::CaseInsensitive) != 0) continue;
        auto action = mRecent->addAction(QFileInfo(path).fileName());
        action->setToolTip(path);
        action->setEnabled(QFileInfo::exists(path));
        connect(action, &QAction::triggered, this, [this, path] { openFile(path); });
    }
    if (mRecent->isEmpty()) mRecent->addAction(QStringLiteral("暂无最近文件"))->setEnabled(false);
}

void UBPDFBoardInterface::openFile(const QString& requested)
{
    if (mBusy) return;
    QScopedValueRollback<bool> busy(mBusy, true);
    QString path = requested;
    if (path.isEmpty()) path = QFileDialog::getOpenFileName(mWindow, QStringLiteral("打开 PDF"), QString(), "PDF (*.pdf)");
    if (path.isEmpty()) return;
    QFile file(path);
    auto document = UBDocumentManager::documentManager()->importFile(file, "");
    if (!document) { QMessageBox::warning(mWindow, "PDFBoard", QStringLiteral("无法打开该文件，当前讲义未切换。")); return; }
    UBApplication::boardController->setActiveDocumentScene(document, 0, true, true);
    UBApplication::documentController->selectDocument(document, true, true);
    UBApplication::applicationController->showBoard();
    path = QFileInfo(path).absoluteFilePath();
    mPdfSources[documentKey()]=path;
    rememberFile(path);
    updatePage();
}

bool UBPDFBoardInterface::writeDocument(const QString& path, bool pdf)
{
    auto doc = UBApplication::boardController->selectedDocument();
    if (!doc) return false;
    UBApplication::boardController->persistCurrentScene(true);
    if (!UBPersistenceManager::persistenceManager()->waitForPendingSaves()) return false;
    QTemporaryDir staging;
    if (!staging.isValid()) return false;
    QString temporary = staging.filePath(pdf ? "export.pdf" : "note.ubz");
    bool ok;
    if (pdf) { UBExportFullPDF exporter; ok = exporter.persistsDocument(doc, temporary); }
    else { UBExportDocument exporter; ok = exporter.persistsDocument(doc, temporary); }
    QFile input(temporary);
    if (!ok || !input.open(QIODevice::ReadOnly) || input.size() < 8) return false;
    const QByteArray signature = input.peek(4);
    if (pdf ? signature != "%PDF" : !signature.startsWith("PK")) return false;
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) return false;
    while (!input.atEnd()) {
        const QByteArray block = input.read(1024 * 1024);
        if (block.isEmpty() || output.write(block) != block.size()) return false;
    }
    return output.commit();
}

bool UBPDFBoardInterface::exportPdf(bool saveAs)
{
    if (mBusy) return false;
    QScopedValueRollback<bool> busy(mBusy, true);
    const auto key=documentKey();
    QString path=mPdfTargets.value(key);
    if(saveAs || path.isEmpty()) path = QFileDialog::getSaveFileName(mWindow, saveAs ? QStringLiteral("批注文件另存为") : QStringLiteral("保存批注文件"), path.isEmpty()?QStringLiteral("annotated.pdf"):path, "PDF (*.pdf)");
    if (path.isEmpty()) return false;
    if (!path.endsWith(".pdf", Qt::CaseInsensitive)) path += ".pdf";
    const QString source=mPdfSources.value(key);
    if (!source.isEmpty() && QFileInfo(source).absoluteFilePath().compare(QFileInfo(path).absoluteFilePath(), Qt::CaseInsensitive) == 0) {
        QMessageBox::warning(mWindow, "PDFBoard", QStringLiteral("请使用新的文件名导出，保留原讲义。")); return false;
    }
    if (!writeDocument(path, true)) QMessageBox::warning(mWindow, "PDFBoard", QStringLiteral("PDF 未导出成功，原有文件未替换。"));
    else { mPdfTargets[key]=QFileInfo(path).absoluteFilePath(); UBApplication::showMessage(QStringLiteral("PDF 已保存：") + path, false); return true; }
    return false;
}

bool UBPDFBoardInterface::confirmClose()
{
    if(mBusy || mConfirmingClose)return false;
    QScopedValueRollback<bool> prompt(mConfirmingClose,true);
    QMessageBox dialog(mWindow);dialog.setObjectName("closeSaveConfirmation");
    dialog.setWindowTitle(QStringLiteral("关闭 PDFBoard"));dialog.setIcon(QMessageBox::NoIcon);
    dialog.setText(QStringLiteral("是否保存当前文档的批注？"));
    dialog.setInformativeText(QStringLiteral("未保存的批注将丢失。"));
    dialog.setStyleSheet(PDFBoardTheme::controls());
    dialog.setStandardButtons(QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel);
    dialog.button(QMessageBox::Save)->setText(QStringLiteral("保存"));
    dialog.button(QMessageBox::Discard)->setText(QStringLiteral("不保存"));
    dialog.button(QMessageBox::Cancel)->setText(QStringLiteral("取消"));
    dialog.setDefaultButton(QMessageBox::Save);dialog.setEscapeButton(QMessageBox::Cancel);
    const auto choice=dialog.exec();
    if(choice==QMessageBox::Save)return exportPdf();
    return choice==QMessageBox::Discard;
}

void UBPDFBoardInterface::createBlankPage(bool before, bool landscape, int background, int paperTone)
{
    UBApplication::boardController->insertBlankPage(before,
        landscape ? QSize(842,595) : QSize(595,842),
        background == 1 ? ruled : background == 2 ? crossed : plain,
        landscape ? QSizeF(841.8898,595.2756) : QSizeF(595.2756,841.8898), paperTone);
    updatePage();
}

void UBPDFBoardInterface::showInsertPageDialog()
{
    dismissThumbnails();
    QDialog dialog(mWindow, Qt::Popup | Qt::FramelessWindowHint);
    dialog.setObjectName("insertPagePanel");
    dialog.setWindowTitle(QStringLiteral("新增页面"));
    dialog.setStyleSheet(PDFBoardTheme::controls()+QStringLiteral(
        "QDialog#insertPagePanel { border: 1px solid #aaa397; }"
        "QWidget#paperChoices, QScrollArea#paperScroll { background: #faf9f5; border: 0; }"
        "QLabel { color: #68645b; font-size: 14px; }"
        "QPushButton { min-height: 38px; min-width: 0; padding: 2px; border: 1px solid #d3cec2; background: #f0eee6; font-size: 13px; }"
        "QPushButton:checked { background: #f1e4d2; color: #a9573d; border: 1px solid #a9573d; }"
        "QPushButton:focus { border-color: #a9573d; }"
        "QPushButton#paperClose { border: 0; background: transparent; font-size: 24px; color: #68645b; }"
        "QPushButton#paperInsert { min-height: 40px; max-height: 40px; background: #f1e4d2; border: 1px solid #a9573d; font-size: 15px; }"));
    QVBoxLayout layout(&dialog);
    layout.setContentsMargins(14,10,14,14); layout.setSpacing(10);
    auto head=new QHBoxLayout;
    auto icon=new QLabel(&dialog); icon->setPixmap(PDFBoardTheme::icon("file-plus").pixmap(30,30));
    head->addWidget(icon); head->addWidget(new QLabel(QStringLiteral("新增页面"),&dialog)); head->addStretch();
    auto close=new QPushButton(QStringLiteral("×"),&dialog);
    close->setObjectName("paperClose"); close->setAccessibleName(QStringLiteral("关闭加页面板"));
    close->setFixedSize(44,44);close->setAutoDefault(false);
    connect(close,&QPushButton::clicked,&dialog,&QDialog::reject);head->addWidget(close);layout.addLayout(head);
    auto scroll=new QScrollArea(&dialog); scroll->setObjectName("paperScroll");
    scroll->setWidgetResizable(true);scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFrameShape(QFrame::NoFrame);
    auto choices=new QWidget; choices->setObjectName("paperChoices");
    auto rows=new QVBoxLayout(choices); rows->setContentsMargins(0,0,0,0); rows->setSpacing(10);
    auto addChoices=[&](const char* name,const QString& label,const QStringList& texts,const QList<int>& ids,int selected) {
        auto group=new QButtonGroup(&dialog);group->setObjectName(name);
        auto row=new QHBoxLayout;row->setSpacing(6);
        auto caption=new QLabel(label,choices);caption->setFixedWidth(36);row->addWidget(caption);
        for(int i=0;i<texts.size();++i) {
            auto button=new QPushButton(texts[i],choices);button->setCheckable(true);button->setAutoDefault(false);
            button->setFixedHeight(44);button->setMinimumWidth(0);button->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
            button->setAccessibleName(label+QStringLiteral("：")+texts[i]);
            group->addButton(button,ids[i]);button->setChecked(ids[i]==selected);row->addWidget(button,1);
        }
        rows->addLayout(row);return group;
    };
    auto position=addChoices("paperPosition",QStringLiteral("位置"),{QStringLiteral("当前页之前"),QStringLiteral("当前页之后")},{1,0},0);
    auto orientation=addChoices("paperOrientation",QStringLiteral("纸张"),{QStringLiteral("A4 横版"),QStringLiteral("A4 竖版")},{1,0},1);
    auto tone=addChoices("paperTone",QStringLiteral("底色"),{QStringLiteral("纯白"),QStringLiteral("暖米白"),QStringLiteral("浅奶油")},{0,1,2},qBound(0,mSettings->value("Page/Tone",1).toInt(),2));
    for(int i=0;i<3;++i) {
        QPixmap swatch(12,12);swatch.fill(UBPaperStyle::color(i));QPainter p(&swatch);p.setPen(QColor("#aaa397"));p.drawRect(0,0,11,11);p.end();
        tone->button(i)->setIcon(QIcon(swatch));tone->button(i)->setIconSize(QSize(12,12));
    }
    auto background=addChoices("paperPattern",QStringLiteral("样式"),{QStringLiteral("空白"),QStringLiteral("横线"),QStringLiteral("方格")},{0,1,2},qBound(0,mSettings->value("Page/Background",0).toInt(),2));
    choices->setMinimumHeight(4*44+3*10);scroll->setWidget(choices);layout.addWidget(scroll,1);
    auto insert=new QPushButton(QStringLiteral("添加页面"),&dialog);insert->setObjectName("paperInsert");insert->setFixedHeight(46);
    insert->setDefault(true);connect(insert,&QPushButton::clicked,&dialog,&QDialog::accept);layout.addWidget(insert);
    // Anchor to the page tools, in logical pixels. Short windows scroll only the choices.
    const QRect windowRect(mWindow->mapToGlobal(QPoint()),mWindow->size());
    const QRect available=windowRect.intersected(mWindow->screen()->availableGeometry()).adjusted(8,8,-8,-8);
    const int bottom=qMin(available.bottom(),mPageToolbar->mapToGlobal(QPoint()).y()-10);
    const int panelHeight=qMin(354,qMax(1,bottom-available.top()+1));
    dialog.resize(qMin(380,available.width()),panelHeight);
    dialog.move(available.right()-dialog.width()+1,bottom-dialog.height()+1);
    if (dialog.exec()!=QDialog::Accepted) return;
    mSettings->setValue("Page/Landscape",orientation->checkedId()==1);
    mSettings->setValue("Page/Tone",tone->checkedId());
    mSettings->setValue("Page/Background",background->checkedId()); mSettings->sync();
    createBlankPage(position->checkedId()==1,orientation->checkedId()==1,background->checkedId(),tone->checkedId());
}

QImage UBPDFBoardInterface::captureLasso(bool annotations)
{
    auto board = UBApplication::boardController;
    auto scene = board->activeScene();
    const QRectF rect = board->controlView()->classroomCaptureRect();
    if (rect.width()<2 || rect.height()<2) return QImage();
    // Four pixels per page unit, capped to 4096 pixels per side (64 MiB).
    const qreal scale = qMin(4.,4096./qMax(rect.width(),rect.height()));
    QImage image((rect.size()*scale).toSize(),QImage::Format_ARGB32_Premultiplied);
    if (image.isNull()) return image;
    image.fill(Qt::white);
    const auto selected = scene->selectedItems();
    QList<QGraphicsItem*> hidden;
    if (!annotations) for (auto item : scene->items())
        if (!item->parentItem() && item!=scene->backgroundObject() && item->isVisible()) { hidden << item; item->setVisible(false); }
    struct RenderState {
        UBItem* model;
        QGraphicsItem* item;
        UBItem::RenderingQuality quality;
        UBItem::CacheBehavior cache;
        QGraphicsItem::CacheMode mode;
    };
    QList<RenderState> states;
    for (auto item : scene->items()) if (auto model = dynamic_cast<UBItem*>(item))
        states.append({model,item,model->renderingQuality(),model->cacheBehavior(),item->cacheMode()});
    const auto oldContext = scene->renderingContext();
    const auto restore = qScopeGuard([&] {
        scene->setRenderingContext(oldContext);
        for (const auto& state : states) {
            state.model->setRenderingQuality(state.quality);
            state.model->setCacheBehavior(state.cache);
            state.item->setCacheMode(state.mode);
        }
        for (auto item : hidden) item->setVisible(true);
        for (auto item : selected) item->setSelected(true);
        scene->updateSelectionFrame();
    });
    scene->setRenderingContext(UBGraphicsScene::NonScreen);
    scene->setRenderingQuality(UBItem::RenderingQualityHigh,UBItem::CacheNotAllowed);
    QPainter painter(&image);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    scene->render(&painter,QRectF(QPointF(),image.size()),rect,Qt::IgnoreAspectRatio);
    painter.end();
    return image;
}

void UBPDFBoardInterface::captureSelection(CaptureDestination destination)
{
    const auto image = captureLasso(true);
    if (image.isNull()) {
        QMessageBox::information(mWindow,QStringLiteral("截图"),QStringLiteral("请从文件菜单选择截取页面区域，再拖动框选。")); return;
    }
    if (destination==CaptureDestination::NewPage) {
        const auto oldScene = UBApplication::boardController->activeScene();
        showInsertPageDialog();
        if (oldScene == UBApplication::boardController->activeScene()) return;
    }
    auto scene = UBApplication::boardController->activeScene();
    const QSizeF paper = scene->nominalSize();
    const qreal scale = qMin(paper.width()*0.85/image.width(),paper.height()*0.65/image.height());
    const QPointF center=destination==CaptureDestination::NewPage ? QPointF(0,-paper.height()/2.+24.+image.height()*scale/2.) : QPointF();
    scene->addPixmap(QPixmap::fromImage(image),nullptr,center,scale,false);
}

void UBPDFBoardInterface::applyClassroomSettings()
{
    if(!mSettings->value("PenThirdPresetV7",false).toBool()) {
        mSettings->setValue("Ink/Pen/2/Width",5.);
        mSettings->setValue("PenThirdPresetV7",true);
    }
    if(!mSettings->value("ClassroomDefaultsV6",false).toBool()) {
        for(int i:{0,2}) { const auto key=QString("Ink/Pen/%1/Width").arg(i);
            if(mSettings->contains(key) && qFuzzyCompare(mSettings->value(key).toDouble(),2.+2*i))mSettings->setValue(key,i==0?3.5:5.);
        }
        if(mSettings->value("HoldShapeSeconds",1).toDouble()==1)mSettings->setValue("HoldShapeSeconds",.5);
        mSettings->setValue("ClassroomDefaultsV6",true);
    }
    auto bounded=[this](const char* key,double fallback,double minimum,double maximum){
        bool ok=false;double value=mSettings->value(key,fallback).toDouble(&ok);
        value=ok && qIsFinite(value)?qBound(minimum,value,maximum):fallback;
        mSettings->setValue(key,value);return value;
    };
    auto view=UBApplication::boardController->controlView();
    // Older versions persisted true even when the teacher never enabled the feature.
    const bool palmEnabled = mSettings->value("PalmEraserOptIn", false).toBool();
    mPalmEraserAction->setChecked(palmEnabled);
    view->configurePalmEraser(palmEnabled, bounded("PalmThreshold", UBBoardView::PalmThresholdDefault,
                                                   UBBoardView::PalmThresholdMin, UBBoardView::PalmThresholdMax));
    view->configureClassroomTiming(qRound(bounded("LaserDurationSeconds",2,.5,10)*1000),
                                  qRound(bounded("HoldShapeSeconds",.5,.5,3)*1000));
    UBDrawingController::drawingController()->classroomFountain = false;
    mSettings->sync();
}

void UBPDFBoardInterface::showSettings()
{
    SettingsDialog dialog(mWindow);dialog.setObjectName("classroomSettingsDialog");
    dialog.setWindowTitle(QStringLiteral("设置"));dialog.setStyleSheet(PDFBoardTheme::controls());
    QVBoxLayout layout(&dialog);layout.setContentsMargins(12,12,12,12);layout.setSpacing(8);
    layout.setSizeConstraint(QLayout::SetNoConstraint);
    auto intro=new QLabel(QStringLiteral("调整课堂操作习惯"),&dialog);
    QFont heading=intro->font();heading.setPointSize(16);heading.setBold(true);intro->setFont(heading);layout.addWidget(intro);
    auto tabs=new QTabWidget(&dialog);tabs->setObjectName("settingsTabs");tabs->setMinimumSize(0,0);layout.addWidget(tabs,1);
    tabs->setStyleSheet("QTabWidget::pane { border: 1px solid #cbc5b8; border-radius: 0px; background: #faf9f5; } QTabBar::tab { min-height: 44px; min-width: 0; padding: 0 12px; margin-right: 4px; color: #625e56; background: #f0eee6; border: 1px solid #cbc5b8; border-radius: 0px; } QTabBar::tab:selected { color: #141413; background: #f1e4d2; border-color: #d97757; } QTabBar::tab:hover { background: #eee7dc; }");
    auto general=new QWidget(tabs);
    auto addScrollableTab=[&](QWidget* page,const QString& title,const QString& name) {
        auto scroll=new QScrollArea(tabs);scroll->setObjectName(name);
        scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setMinimumSize(0,0);scroll->setWidget(page);
        QScroller::grabGesture(scroll->viewport(),QScroller::TouchGesture);
        tabs->addTab(scroll,title);
    };
    addScrollableTab(general,QStringLiteral("课堂操作"),"settingsGeneralScroll");
    auto generalLayout=new QVBoxLayout(general);
    QVBoxLayout* parameterLayout=generalLayout;
    auto addParameter=[&](const QString& title,const QString& explanation,const char* name,const char* key,
                         double minimum,double maximum,double fallback,int decimals){
        auto label=new QLabel(title,&dialog);QFont font=label->font();font.setBold(true);label->setFont(font);parameterLayout->addWidget(label);
        auto row=new QHBoxLayout;row->setSpacing(16);
        auto slider=new QSlider(Qt::Horizontal,&dialog);slider->setObjectName(QString(name)+"Slider");slider->setMinimumHeight(44);
        const int units=decimals?10:1;slider->setRange(qRound(minimum*units),qRound(maximum*units));
        auto value=new QDoubleSpinBox(&dialog);value->setObjectName(name);value->setRange(minimum,maximum);value->setDecimals(decimals);
        value->setSingleStep(1./units);value->setSuffix(decimals?QStringLiteral(" 秒"):QStringLiteral(" 像素"));value->setMinimumSize(140,44);
        value->setAccessibleName(title);slider->setAccessibleName(title);label->setBuddy(value);
        value->setValue(mSettings->value(key,fallback).toDouble());slider->setValue(qRound(value->value()*units));
        connect(slider,&QSlider::valueChanged,value,[value,units](int v){value->setValue(double(v)/units);});
        connect(value,qOverload<double>(&QDoubleSpinBox::valueChanged),slider,[slider,units](double v){slider->setValue(qRound(v*units));});
        row->addWidget(slider,1);row->addWidget(value);parameterLayout->addLayout(row);
        auto hint=new QLabel(explanation,&dialog);hint->setWordWrap(true);parameterLayout->addWidget(hint);
        return value;
    };
    auto palmEnabled=new QCheckBox(QStringLiteral("启用大触点临时橡皮"),general);palmEnabled->setObjectName("settingPalmEnabled");palmEnabled->setMinimumHeight(44);palmEnabled->setChecked(mPalmEraserAction->isChecked());generalLayout->addWidget(palmEnabled);
    auto palm=addParameter(QStringLiteral("触摸 · 大触点橡皮识别阈值"),QStringLiteral("触点短边达到阈值时触发中号橡皮。调小更灵敏，调大可减少误擦。"),"settingPalm","PalmThreshold",UBBoardView::PalmThresholdMin,UBBoardView::PalmThresholdMax,UBBoardView::PalmThresholdDefault,0);
    auto palmSlider=dialog.findChild<QSlider*>("settingPalmSlider");palm->setEnabled(palmEnabled->isChecked());palmSlider->setEnabled(palmEnabled->isChecked());
    connect(palmEnabled,&QCheckBox::toggled,palm,&QWidget::setEnabled);connect(palmEnabled,&QCheckBox::toggled,palmSlider,&QWidget::setEnabled);
    auto laser=addParameter(QStringLiteral("激光 · 松手后消失时间"),QStringLiteral("包含淡出过程。按住时保持明亮，再次书写时未消失的轨迹一起恢复亮度。"),"settingLaser","LaserDurationSeconds",.5,10,2,1);
    auto hold=addParameter(QStringLiteral("书写 · 手写规整等待时间"),QStringLiteral("停顿且不抬手达到此时间后规整图形。调长可减少正常书写中的误触发。"),"settingHold","HoldShapeSeconds",.5,3,.5,1);
    generalLayout->addStretch();
    auto updates=new QWidget(tabs);addScrollableTab(updates,QStringLiteral("软件更新"),"settingsUpdatesScroll");
    auto updateLayout=new QVBoxLayout(updates);
    auto autoCheck=new QCheckBox(QStringLiteral("自动检查新版本"),updates);autoCheck->setObjectName("settingAutoCheck");autoCheck->setMinimumHeight(44);autoCheck->setChecked(mSettings->value("Updates/AutoCheck",true).toBool());updateLayout->addWidget(autoCheck);
    auto autoDownload=new QCheckBox(QStringLiteral("后台下载变化文件"),updates);autoDownload->setObjectName("settingAutoDownload");autoDownload->setMinimumHeight(44);autoDownload->setChecked(mSettings->value("Updates/AutoDownload",true).toBool());updateLayout->addWidget(autoDownload);
    auto updateHint=new QLabel(QStringLiteral("不会自动重启或打断书写。下载完成后，请在文件菜单的软件更新中选择更新并重启。断网时仍可正常使用。"),updates);updateHint->setWordWrap(true);updateLayout->addWidget(updateHint);updateLayout->addStretch();
    auto footer=new QLabel(QStringLiteral("保存后记住设置，从下一次操作开始生效。"),&dialog);footer->setWordWrap(true);layout.addWidget(footer);
    QDialogButtonBox buttons(QDialogButtonBox::RestoreDefaults|QDialogButtonBox::Cancel|QDialogButtonBox::Save);
    buttons.button(QDialogButtonBox::RestoreDefaults)->setText(QStringLiteral("恢复默认"));buttons.button(QDialogButtonBox::RestoreDefaults)->setObjectName("restoreSettingsDefaults");
    buttons.button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));buttons.button(QDialogButtonBox::Save)->setText(QStringLiteral("保存"));buttons.button(QDialogButtonBox::Save)->setObjectName("primaryAction");
    for(auto button:buttons.buttons())button->setMinimumHeight(44);
    layout.addWidget(&buttons);
    connect(buttons.button(QDialogButtonBox::RestoreDefaults),&QPushButton::clicked,&dialog,[=]{autoCheck->setChecked(true);autoDownload->setChecked(true);palmEnabled->setChecked(false);palm->setValue(UBBoardView::PalmThresholdDefault);laser->setValue(2);hold->setValue(.5);});
    connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    if(dialog.exec()!=QDialog::Accepted)return;
    mSettings->setValue("Updates/AutoCheck",autoCheck->isChecked());mSettings->setValue("Updates/AutoDownload",autoDownload->isChecked());
    mSettings->setValue("PalmEraserOptIn",palmEnabled->isChecked());
    mSettings->setValue("PalmThreshold",palm->value());mSettings->setValue("LaserDurationSeconds",laser->value());mSettings->setValue("HoldShapeSeconds",hold->value());
    applyClassroomSettings();
}

void UBPDFBoardInterface::finishRectCapture(bool accepted)
{
    auto drawing=UBDrawingController::drawingController();
    if(drawing->stylusTool()!=UBStylusTool::Capture)return;
    if(accepted && UBApplication::boardController->controlView()->classroomCaptureRect().isValid()){
        QDialog dialog(mWindow);dialog.setObjectName("pageCaptureDialog");dialog.setWindowTitle(QStringLiteral("截取页面区域"));dialog.setStyleSheet(PDFBoardTheme::controls());
        QVBoxLayout layout(&dialog);layout.setContentsMargins(20,20,20,20);layout.setSpacing(16);
        const QSize available = mWindow->size().boundedTo(mWindow->screen()->availableGeometry().size());
        const QSize previewLimit(qMax(1,qMin(480,available.width()-64)), qMax(1,qMin(260,available.height()-280)));
        QLabel preview;preview.setAlignment(Qt::AlignCenter);preview.setMinimumSize(0,0);layout.addWidget(&preview);
        preview.setPixmap(QPixmap::fromImage(captureLasso(true)).scaled(previewLimit,Qt::KeepAspectRatio,Qt::SmoothTransformation));
        int destination=-1;
        for(int i=1;i<=2;++i){auto button=new QPushButton(QStringList{QStringLiteral("粘贴到当前页"),QStringLiteral("新建页并粘贴…")}[i-1],&dialog);
            button->setObjectName(QString("captureDestination%1").arg(i));button->setMinimumHeight(44);layout.addWidget(button);
            connect(button,&QPushButton::clicked,&dialog,[&,i]{destination=i;dialog.accept();});}
        QPushButton cancel(QStringLiteral("取消"));cancel.setMinimumHeight(44);layout.addWidget(&cancel);connect(&cancel,&QPushButton::clicked,&dialog,&QDialog::reject);
        if(dialog.exec()==QDialog::Accepted && destination>=0)captureSelection(destination==1 ? CaptureDestination::CurrentPage : CaptureDestination::NewPage);
    }
    drawing->setStylusTool(mCapturePreviousTool);
}
