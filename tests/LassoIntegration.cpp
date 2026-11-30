// SPDX-License-Identifier: GPL-3.0-only
// Separate test executable, linked against the real application objects.
#include "core/UBApplication.h"
#include "core/UBSettings.h"
#include "board/UBBoardController.h"
#include "board/UBBoardView.h"
#include "board/UBDrawingController.h"
#include "domain/UBGraphicsScene.h"
#include "domain/UBGraphicsStrokesGroup.h"
#include "domain/UBGraphicsItemDelegate.h"
#include "domain/UBGraphicsDelegateFrame.h"
#include "domain/UBSelectionFrame.h"
#include "gui/UBMainWindow.h"
#include "board/UBBoardPaletteManager.h"
#include "gui/UBLeftPalette.h"
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QEventLoop>
#include <QSettings>
#include <QMenu>
#include <QDialog>
#include <QFileDialog>
#include <QLineEdit>
#include <QScrollBar>
#include <QGraphicsSceneMouseEvent>
#include <QMessageBox>
#include "gui/UBThumbnail.h"
#include "gui/UBThumbnailScene.h"
#include "document/UBDocument.h"
#include <QSlider>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QPushButton>
#include "gui/UBPDFBoardTheme.h"
#include "domain/UBGraphicsPolygonItem.h"
#include "core/UBDocumentManager.h"
#include "document/UBDocumentProxy.h"
#include "gui/UBPDFBoardInterface.h"
#include "core/UBPersistenceManager.h"
#include "adaptors/UBSvgSubsetAdaptor.h"
#include "adaptors/UBExportFullPDF.h"

#include "TouchIntegration.h"
#include "HoldShapeIntegration.h"
#include "ClassroomTouchRevision.h"
#include "pdf/XPDFRenderer.h"
#include "PdfFontAudit.h"
#include "ShapeEditIntegration.h"
#include "FloatingTouchIntegration.h"
#include "InkMaterialIntegration.h"
#include "SettingsIntegration.h"
#include "CaptureAndInkRegression.h"
#include "update/UBUpdateController.h"
#include "UpdateDialogIntegration.h"

#include "ClassroomPolishIntegration.h"
#include "PaperStyleIntegration.h"
#include "CopyHardeningIntegration.h"

static int integrationResult = 0;

static void runLassoIntegration()
{
    const auto directory = QDir::cleanPath(UBSettings::userDataDirectory());
    if (!directory.endsWith("/lasso-test-data", Qt::CaseInsensitive)) {
        QApplication::exit(3);
        return;
    }
    if (runPdfFontAudit()) return;
    QJsonArray checks, skipped;
    bool passed = true;
    auto check = [&](const char* name, bool ok) {
        checks.append(QJsonObject{{"check", name}, {"passed", ok}});
        passed &= ok;
        QFile progress(directory + "/classroom-progress.json");
        if (progress.open(QIODevice::WriteOnly)) progress.write(QJsonDocument(checks).toJson());
    };
    if(QCoreApplication::arguments().contains("--test-settings-only") || QCoreApplication::arguments().contains("--test-copy-only")) {
        const bool copyOnly = QCoreApplication::arguments().contains("--test-copy-only");
        if (copyOnly) runCopyHardeningIntegration(check,directory);
        else runSettingsIntegration(check,directory);
        QFile report(directory+"/lasso-results.json");report.open(QIODevice::WriteOnly);
        report.write(QJsonDocument(QJsonObject{{"passed",passed},{"checks",checks},{"skipped",skipped},{"scope",copyOnly ? "copy-only" : "settings-only"}}).toJson());report.close();
        QTimer::singleShot(100,[]{if(auto box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))if(box->objectName()=="closeSaveConfirmation")box->button(QMessageBox::Discard)->click();});
        UBApplication::mainWindow->close();
        return;
    }
    check("options start unpinned and closed",!UBApplication::mainWindow->findChild<QAction*>("pinToolOptions")->isChecked() && !UBApplication::mainWindow->findChild<QToolBar*>("pdfBoardToolOptions")->isVisible());
    check("fountain selector is absent and ordinary pen is active", !UBApplication::mainWindow->findChild<QComboBox*>("penType") && !UBDrawingController::drawingController()->classroomFountain);
    auto board = UBApplication::boardController;
    auto view = board->controlView();
    auto scene = board->activeScene();
    auto drawing = UBDrawingController::drawingController();
    {
        const QString working=UBSettings::userDocumentDirectory();
        QFile marker(directory+"/session-working-path.txt");marker.open(QIODevice::WriteOnly);marker.write(working.toUtf8());
        check("classroom documents use disposable session storage",working.contains("PDFBoard-session-") && !working.startsWith(directory));
        check("new launch starts with one blank page",board->selectedDocument()->pageCount()==1 && scene->isEmpty());
        auto save=UBApplication::mainWindow->findChild<QAction*>("saveAnnotatedPdf");
        check("manual annotation save is present without alternate shortcut",save && save->shortcuts().isEmpty());
    }
    if(QCoreApplication::arguments().contains("--shutdown-probe")) {
        if(QCoreApplication::arguments().contains("--window-close"))UBApplication::mainWindow->close();
        else UBApplication::mainWindow->actionQuit->trigger();
        return;
    }

    check("default first page is physical A4 landscape", scene->nominalSize()==QSize(842,595) && qAbs(scene->classroomPaperPoints.width()-841.8898)<0.01);
    {
        auto empty = std::make_shared<UBGraphicsScene>(std::shared_ptr<UBDocumentProxy>(),false);
        empty->setNominalSize(QSize(1024,768));
        check("legacy empty whiteboard normalizes to A4", empty->normalizeEmptyClassroomPage() && empty->nominalSize()==QSize(595,842));
        empty->setNominalSize(QSize(842,595));
        empty->normalizeEmptyClassroomPage();
        check("existing A4 landscape stays landscape", empty->nominalSize()==QSize(842,595) && empty->classroomPaperPoints.width()>841.8);
        empty->setNominalSize(QSize(1024,768));
        QPainterPath ink; ink.moveTo(0,0); ink.lineTo(100,50);
        empty->addClassroomPath(ink,QPen(Qt::black,3));
        check("existing ink prevents automatic page conversion", !empty->normalizeEmptyClassroomPage() && empty->nominalSize()==QSize(1024,768));
    }

    auto stroke = [&](QPointF a, QPointF b) {
        drawing->setStylusTool(UBStylusTool::Pen);
        scene->inputDevicePress(a, 1.0, Qt::NoModifier);
        scene->inputDeviceMove(b, 1.0, Qt::NoModifier);
        scene->inputDeviceRelease(UBStylusTool::Pen, Qt::NoModifier);
    };
    stroke(QPointF(-150, -60), QPointF(-70, -30));
    stroke(QPointF(-150, 10), QPointF(-70, 40));
    stroke(QPointF(150, 10), QPointF(230, 40));
    auto countStrokes = [&] {
        int count = 0;
        for (auto item : scene->items()) if (item->type() == UBGraphicsStrokesGroup::Type) ++count;
        return count;
    };
    check("three real editable strokes created", countStrokes() == 3);
    drawing->setStylusTool(UBStylusTool::Selector);
    QApplication::processEvents();
    for (auto item : scene->items()) if (item->type() == UBGraphicsStrokesGroup::Type) item->setSelected(true);
    scene->updateSelectionFrame();
    auto initialOptions = UBApplication::mainWindow->findChild<QToolBar*>("pdfBoardToolOptions");
    for (auto a : initialOptions->actions()) if (a->text() == QStringLiteral("重新圈选")) a->trigger();
    check("reselect clears previous large selection without changing ink", scene->selectedItems().isEmpty() && countStrokes()==3);
    auto mouse = [&](QEvent::Type type, QPointF point) {
        QPoint local = view->mapFromScene(point);
        QMouseEvent event(type, QPointF(local), QPointF(view->viewport()->mapToGlobal(local)),
            type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
            type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(view->viewport(), &event);
    };
    auto lasso = [&] {
        mouse(QEvent::MouseButtonPress, QPointF(-190,-100));
        mouse(QEvent::MouseMove, QPointF(-35,-95));
        mouse(QEvent::MouseMove, QPointF(-20,75));
        mouse(QEvent::MouseMove, QPointF(-180,90));
        mouse(QEvent::MouseButtonRelease, QPointF(-190,-100));
    };
    lasso();
    check("lasso selects two enclosed strokes only", scene->selectedItems().size() == 2);
    auto legacyControlsVisible = [&] {
        for (auto item : scene->items())
            if (item->isVisible() && (item->type() == DelegateButton::Type
                || item->type() == UBGraphicsDelegateFrame::Type || item->type() == UBSelectionFrame::Type)) return true;
        return false;
    };
    check("multiple selection has no legacy frames or buttons", !legacyControlsVisible());
    view->viewport()->grab().save(directory + "/selection-preview.png");
    auto selectedForVisual = scene->selectedItems();
    if (!selectedForVisual.isEmpty()) selectedForVisual.first()->setSelected(false);
    scene->updateSelectionFrame();
    check("single selection has no legacy frames or buttons", !legacyControlsVisible());
    scene->deselectAllItems(); scene->updateSelectionFrame();
    mouse(QEvent::MouseButtonPress, QPointF(-190,-100));
    mouse(QEvent::MouseMove, QPointF(-105,-95));
    mouse(QEvent::MouseMove, QPointF(-105,75));
    mouse(QEvent::MouseMove, QPointF(-190,90));
    mouse(QEvent::MouseButtonRelease, QPointF(-190,-100));
    check("partial overlap selects both entire strokes without splitting", scene->selectedItems().size() == 2 && countStrokes() == 3);
    scene->deselectAllItems(); scene->updateSelectionFrame();
    auto smallLasso = [&](const QRectF& rect) {
        mouse(QEvent::MouseButtonPress, rect.topLeft());
        mouse(QEvent::MouseMove, rect.topRight());
        mouse(QEvent::MouseMove, rect.bottomRight());
        mouse(QEvent::MouseMove, rect.bottomLeft());
        mouse(QEvent::MouseButtonRelease, rect.topLeft());
    };
    smallLasso(QRectF(-118,-53,10,12));
    check("small lasso crossing stroke middle selects the entire stroke", scene->selectedItems().size() == 1 && countStrokes() == 3);
    scene->deselectAllItems(); scene->updateSelectionFrame();
    smallLasso(QRectF(-145,-38,8,6));
    check("empty area inside stroke bounding box does not select ink", scene->selectedItems().isEmpty());
    view->scale(1.4, 1.4);
    lasso();
    check("lasso coordinates remain correct after zoom", scene->selectedItems().size() == 2);
    scene->deselectAllItems(); scene->updateSelectionFrame();
    mouse(QEvent::MouseButtonPress, QPointF(-190,-100));
    mouse(QEvent::MouseMove, QPointF(-35,-95));
    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QApplication::sendEvent(view, &escape);
    mouse(QEvent::MouseButtonRelease, QPointF(-190,90));
    check("escape cancels unfinished lasso", scene->selectedItems().isEmpty());
    lasso();
    auto selected = scene->selectedItems();
    QGraphicsItem* outsideStroke = nullptr;
    for (auto item : scene->items())
        if (item->type() == UBGraphicsStrokesGroup::Type && !item->isSelected()) outsideStroke = item;
    const auto outsideTransform = outsideStroke ? outsideStroke->sceneTransform() : QTransform();
    if (selected.size() == 2) {
        const auto firstPos = selected[0]->scenePos();
        const auto secondPos = selected[1]->scenePos();
        mouse(QEvent::MouseButtonPress, QPointF(-110,-5));
        mouse(QEvent::MouseMove, QPointF(-60,65));
        mouse(QEvent::MouseButtonRelease, QPointF(-60,65));
        check("drag moves both selected strokes", (selected[0]->scenePos()-firstPos).manhattanLength() > 10
            && (selected[1]->scenePos()-secondPos).manhattanLength() > 10);
        UBApplication::undoStack->undo();
        check("one undo restores both positions", QLineF(selected[0]->scenePos(), firstPos).length() < 1
            && QLineF(selected[1]->scenePos(), secondPos).length() < 1);
        QRectF bounds;
        for (auto item : selected) bounds |= item->sceneBoundingRect();
        const QPointF anchor = bounds.topLeft();
        const QPointF corner = bounds.bottomRight();
        const auto point0 = selected[0]->mapToScene(QPointF());
        const auto point1 = selected[1]->mapToScene(QPointF());
        mouse(QEvent::MouseButtonPress, corner);
        mouse(QEvent::MouseMove, anchor + (corner - anchor) * 1.5);
        mouse(QEvent::MouseButtonRelease, anchor + (corner - anchor) * 1.5);
        check("corner handle scales the entire selection proportionally",
            QLineF(selected[0]->mapToScene(QPointF()), anchor + (point0-anchor)*1.5).length() < 2
            && QLineF(selected[1]->mapToScene(QPointF()), anchor + (point1-anchor)*1.5).length() < 2);
        UBApplication::undoStack->undo();
        check("one undo restores both scaled strokes", QLineF(selected[0]->mapToScene(QPointF()),point0).length()<1
            && QLineF(selected[1]->mapToScene(QPointF()),point1).length()<1);
        const auto center = bounds.center();
        const qreal scale = std::hypot(view->transform().m11(), view->transform().m12());
        const QPointF rotateStart(center.x(), bounds.top() - 28 / scale);
        const auto originalFrame = view->selectionFramePolygon();
        QTransform rotation;
        rotation.translate(center.x(),center.y()); rotation.rotate(45); rotation.translate(-center.x(),-center.y());
        const QPointF rotateEnd = rotation.map(rotateStart);
        mouse(QEvent::MouseButtonPress,rotateStart);
        mouse(QEvent::MouseMove,rotateEnd);
        mouse(QEvent::MouseButtonRelease,rotateEnd);
        check("rotation handle rotates both strokes around shared center",
            QLineF(selected[0]->mapToScene(QPointF()),rotation.map(point0)).length()<2
            && QLineF(selected[1]->mapToScene(QPointF()),rotation.map(point1)).length()<2);
        const auto rotatedFrame = view->selectionFramePolygon();
        bool stableFrame = rotatedFrame.size() == 4;
        for (int i = 0; i < 4; ++i) {
            stableFrame &= QLineF(rotatedFrame[i], rotation.map(originalFrame[i])).length() < 2;
            stableFrame &= qAbs(QLineF(rotatedFrame[i],rotatedFrame[(i+1)%4]).length()
                - QLineF(originalFrame[i],originalFrame[(i+1)%4]).length()) < 0.01;
        }
        check("45 degree rotation preserves frame sides and corner identities after release", stableFrame);
        view->viewport()->grab().save(directory + "/selection-preview.png");
        mouse(QEvent::MouseButtonPress, rotatedFrame[2]);
        mouse(QEvent::MouseMove, rotatedFrame[0] + (rotatedFrame[2]-rotatedFrame[0])*1.25);
        mouse(QEvent::MouseButtonRelease, rotatedFrame[0] + (rotatedFrame[2]-rotatedFrame[0])*1.25);
        auto scaledFrame = view->selectionFramePolygon();
        check("rotated corner remains usable for proportional scaling",
            QLineF(scaledFrame[2],rotatedFrame[0]+(rotatedFrame[2]-rotatedFrame[0])*1.25).length()<2);
        UBApplication::undoStack->undo();
        check("undo scale preserves rotated orientation", QLineF(view->selectionFramePolygon()[1],rotatedFrame[1]).length()<0.01);
        const auto rotatedTop = (rotatedFrame[0]+rotatedFrame[1])/2;
        const auto rotatedCenter = (rotatedFrame[0]+rotatedFrame[2])/2;
        const auto normal = rotatedTop-rotatedCenter;
        const auto nextHandle = rotatedTop + normal * (28 / (scale * std::hypot(normal.x(),normal.y())));
        QTransform furtherRotation;
        furtherRotation.translate(rotatedCenter.x(),rotatedCenter.y());
        furtherRotation.rotate(30);
        furtherRotation.translate(-rotatedCenter.x(),-rotatedCenter.y());
        mouse(QEvent::MouseButtonPress,nextHandle);
        mouse(QEvent::MouseMove,furtherRotation.map(nextHandle));
        mouse(QEvent::MouseButtonRelease,furtherRotation.map(nextHandle));
        check("rotated handle supports a second rotation without resetting direction",
            QLineF(view->selectionFramePolygon()[1],furtherRotation.map(rotatedFrame[1])).length()<2);
        UBApplication::undoStack->undo();
        UBApplication::undoStack->undo();
        check("one undo restores both rotated strokes", QLineF(selected[0]->mapToScene(QPointF()),point0).length()<1
            && QLineF(selected[1]->mapToScene(QPointF()),point1).length()<1);
        check("undo rotation restores original frame", QLineF(view->selectionFramePolygon()[1],originalFrame[1]).length()<0.01);
        UBApplication::undoStack->redo();
        check("redo rotation restores oriented frame", QLineF(view->selectionFramePolygon()[1],rotatedFrame[1]).length()<0.01);
        UBApplication::undoStack->undo();
        const QList<QPair<qreal,qreal>> snapCases = {{3,0},{87,90},{182,180},{268,270},{12,12}};
        for (const auto& snap : snapCases) {
            QTransform requested;
            requested.translate(center.x(),center.y()); requested.rotate(snap.first); requested.translate(-center.x(),-center.y());
            QTransform expected;
            expected.translate(center.x(),center.y()); expected.rotate(snap.second); expected.translate(-center.x(),-center.y());
            const int before = UBApplication::undoStack->index();
            mouse(QEvent::MouseButtonPress,rotateStart);
            mouse(QEvent::MouseMove,requested.map(rotateStart));
            mouse(QEvent::MouseButtonRelease,requested.map(rotateStart));
            const auto frame = view->selectionFramePolygon();
            check("rotation snaps near cardinal direction and stays free outside threshold",
                QLineF(frame[1],expected.map(originalFrame[1])).length()<1.5);
            if (UBApplication::undoStack->index()>before) UBApplication::undoStack->undo();
        }
        check("editing the two selected strokes leaves outside stroke unchanged",
            outsideStroke && outsideStroke->sceneTransform() == outsideTransform);
    }
    auto options = UBApplication::mainWindow->findChild<QToolBar*>("pdfBoardToolOptions");
    auto action = [&](const QString& name) {
        for (auto a : options->actions()) if (a->text() == name) { a->trigger(); return; }
        check("required selection action exists", false);
    };
    lasso();
    action(QStringLiteral("拷贝"));
    check("direct copy duplicates two editable strokes", countStrokes() == 5);
    check("direct copy selects only new strokes",scene->selectedItems().size()==2);
    UBApplication::undoStack->undo();check("one undo removes entire copy",countStrokes()==3);
    UBApplication::undoStack->redo();check("one redo restores entire copy",countStrokes()==5);
    // Re-select the original region after the copy test on a fresh undo state.
    while (countStrokes() > 3 && UBApplication::undoStack->canUndo()) UBApplication::undoStack->undo();
    scene->deselectAllItems(); scene->updateSelectionFrame();
    lasso();
    action(QStringLiteral("删除"));
    check("delete removes selected strokes only", countStrokes() == 1);
    UBApplication::undoStack->undo();
    check("one undo restores deleted selection", countStrokes() == 3);
    scene->deselectAllItems(); scene->updateSelectionFrame();
    lasso();
    bool obsolete = false;
    for (auto a : options->actions()) obsolete |= a->text()==QStringLiteral("剪切") || a->text()==QStringLiteral("粘贴");
    check("selection cut and paste actions are absent", !obsolete);
    auto ui = dynamic_cast<UBPDFBoardInterface*>(UBApplication::mainWindow->findChild<QObject*>("pdfBoardInterface"));
    auto width = UBApplication::mainWindow->findChild<QDoubleSpinBox*>("inkWidth");
    auto style = UBApplication::mainWindow->findChild<QComboBox*>("inkStyle");
    drawing->setStylusTool(UBStylusTool::Pen);
    auto preset = [&](int i) { UBApplication::mainWindow->findChild<QAction*>(QString("inkPreset%1").arg(i))->trigger(); UBApplication::mainWindow->findChild<QMenu*>("inkPresetEditor")->hide(); };
    preset(2); check("third pen preset is corrected to five",drawing->currentToolWidth()==5.);
    preset(0); width->setValue(3.5); style->setCurrentIndex(1);
    preset(1); width->setValue(7); style->setCurrentIndex(0);
    preset(0);
    check("pen presets restore independent width and dash", drawing->currentToolWidth()==3.5 && drawing->classroomDashed());
    drawing->setStylusTool(UBStylusTool::Marker); preset(0); width->setValue(22); style->setCurrentIndex(0);
    drawing->setStylusTool(UBStylusTool::Pen);
    check("marker changes preserve pen preset", drawing->currentToolWidth()==3.5 && drawing->classroomDashed());
    QSettings saved(directory+"/PDFBoardInterface.ini",QSettings::IniFormat);
    check("preset values persisted to disk", saved.value("Ink/Pen/0/Width").toDouble()==3.5 && saved.value("Ink/Pen/0/Dashed").toBool() && saved.value("Ink/Marker/0/Width").toDouble()==22);
    check("classroom interface available", ui != nullptr);
    ui->createBlankPage(false,true,0); scene=board->activeScene();
    auto drag = [&](QPointF from,QPointF to) { mouse(QEvent::MouseButtonPress,from); mouse(QEvent::MouseMove,to); mouse(QEvent::MouseButtonRelease,to); };
    style->setCurrentIndex(0);
    auto colorAction=UBApplication::mainWindow->findChild<QAction*>("inkColor_e53935");
    colorAction->trigger();
    preset(1); check("line preset switch preserves independent red color",drawing->currentToolColor().name()=="#e53935");
    preset(0); style->setCurrentIndex(0);
    drag(QPointF(-100,-20),QPointF(100,-20));
    bool redInk=false; for(auto item:scene->items()) if(auto polygon=dynamic_cast<UBGraphicsPolygonItem*>(item)) redInk |= polygon->color().name()=="#e53935";
    check("solid pen uses edited preset color",redInk);
    UBApplication::undoStack->undo();
    drawing->setStylusTool(UBStylusTool::Marker);
    drag(QPointF(-100,-20),QPointF(100,-20));
    bool translucent=false; for(auto item:scene->items()) if(auto polygon=dynamic_cast<UBGraphicsPolygonItem*>(item)) translucent |= polygon->color().alphaF()<0.5;
    check("marker uses independent translucent ink",translucent);
    UBApplication::undoStack->undo(); drawing->setStylusTool(UBStylusTool::Pen); style->setCurrentIndex(1);
    drag(QPointF(-200,-180),QPointF(200,-180));
    check("dashed freehand creates one editable stroke",countStrokes()==1);
    int contours=0; for(auto item:scene->items()) if(item->type()==UBGraphicsStrokesGroup::Type) contours=item->childItems().size();
    check("dash geometry contains separate visible segments",contours>2);
    UBApplication::undoStack->undo(); check("dashed stroke undoes in one step",countStrokes()==0);
    UBApplication::undoStack->redo();
    drawing->setStylusTool(UBStylusTool::Line); style->setCurrentIndex(0);
    auto shape=UBApplication::mainWindow->findChild<QComboBox*>("inkShape");
    drawing->setStylusTool(UBStylusTool::Pen);
    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    if(!shape->isVisible()) {
        auto bar=UBApplication::mainWindow->findChild<QToolBar*>("pdfBoardToolbar");
        qobject_cast<QToolButton*>(bar->widgetForAction(UBApplication::mainWindow->actionPen))->click();
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    }
    check("shape chooser is available under primary pen",shape->isVisible());
    check("square is not a separate tool",shape->count()==5 && shape->findText(QStringLiteral("正方形"))<0);
    const int beforeSquare=countStrokes();
    QSet<QGraphicsItem*> beforeSquareItems;
    for(auto item:scene->items()) beforeSquareItems.insert(item);
    const auto shapeColor=drawing->currentToolColor();
    shape->setCurrentIndex(1);
    drag(QPointF(-200,-100),QPointF(-110,-50));
    QGraphicsItem* square=nullptr;
    for(auto item:scene->items()) if(item->type()==UBGraphicsStrokesGroup::Type && !beforeSquareItems.contains(item)) square=item;
    check("rectangle tool preserves unequal sides",square && square->sceneBoundingRect().width()>square->sceneBoundingRect().height()*1.5 && countStrokes()==beforeSquare+1);
    check("shape mode preserves primary pen and ink color",UBApplication::mainWindow->actionPen->isChecked() && drawing->currentToolColor()==shapeColor);
    UBApplication::undoStack->undo();
    shape->setCurrentIndex(4);
    check("freehand curve option returns to pen",drawing->stylusTool()==UBStylusTool::Pen && countStrokes()==beforeSquare);
    for(int i=0;i<4;++i) { shape->setCurrentIndex(i); drag(QPointF(-200,-100+i*70),QPointF(-50,-50+i*70)); }
    check("line rectangle circle ellipse each create a selectable object",countStrokes()==5);
    QGraphicsItem* circle=nullptr;
    for(auto item:scene->items()) if(item->type()==UBGraphicsStrokesGroup::Type && item->sceneBoundingRect().center().y()>90 && item->sceneBoundingRect().height()>100) circle=item;
    check("circle maintains equal width and height",circle && qAbs(circle->sceneBoundingRect().width()-circle->sceneBoundingRect().height())<0.1);
    drawing->setStylusTool(UBStylusTool::Selector);
    scene->deselectAllItems(); smallLasso(QRectF(-230,-210,470,470));
    const auto captured=ui->captureLasso(true); const auto background=ui->captureLasso(false);
    check("lasso capture renders high resolution annotations independently of selection overlay",!captured.isNull() && captured.width()>1000 && captured!=background);
    captured.save(directory+"/classroom-capture.png");
    drawing->setStylusTool(UBStylusTool::Eraser);
    scene->inputDevicePress(QPointF(-200,-180),1.,Qt::NoModifier);
    scene->inputDeviceMove(QPointF(-185,-180),1.,Qt::NoModifier);
    scene->inputDeviceRelease(UBStylusTool::Eraser,Qt::NoModifier);
    check("partial eraser edits vector dashed ink",ui->captureLasso(true)!=captured);
    UBApplication::undoStack->undo();
    check("undo restores erased vector ink",ui->captureLasso(true)==captured);
    auto pause = [](int ms) { QEventLoop loop; QTimer::singleShot(ms,&loop,&QEventLoop::quit); loop.exec(QEventLoop::ExcludeUserInputEvents); };
    drawing->setStylusTool(UBStylusTool::Pointer);
    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    const int undoIndex=UBApplication::undoStack->index();
    mouse(QEvent::MouseButtonPress,QPointF(10,10)); mouse(QEvent::MouseMove,QPointF(160,120));
    pause(2200);
    check("laser stays visible while held beyond two seconds",view->classroomGestureActive() && view->classroomLaserCount()==1);
    const auto laserCapture=ui->captureLasso(true);
    check("laser is excluded from page content capture",laserCapture==captured);
    mouse(QEvent::MouseButtonRelease,QPointF(160,120));
    check("laser retains trail immediately after release",!view->classroomGestureActive() && view->classroomLaserCount()==1);
    pause(700);
    check("shared laser group starts fading",view->classroomLaserOpacity()<0.8 && view->classroomLaserOpacity()>0.1);
    mouse(QEvent::MouseButtonPress,QPointF(40,20)); mouse(QEvent::MouseMove,QPointF(120,20));
    check("new stroke restores all remaining laser paths",view->classroomLaserCount()==2 && view->classroomLaserOpacity()==1.);
    pause(2200);
    check("holding a later stroke preserves earlier laser strokes",view->classroomLaserCount()==2 && view->classroomLaserOpacity()==1.);
    mouse(QEvent::MouseButtonRelease,QPointF(120,20));
    pause(2150);
    check("laser fades completely after release without undo entries",view->classroomLaserCount()==0 && UBApplication::undoStack->index()==undoIndex);
    if(circle) circle->setTransform(QTransform().rotate(23));
    const QRectF circleBounds=circle ? circle->sceneBoundingRect():QRectF();
    board->persistCurrentScene(true);
    UBPersistenceManager::persistenceManager()->waitForPendingSaves();
    const auto loaded=UBSvgSubsetAdaptor::loadScene(board->selectedDocument(),board->activeSceneIndex());
    int loadedStrokes=0; if(loaded) for(auto item:loaded->items()) if(item->type()==UBGraphicsStrokesGroup::Type) ++loadedStrokes;
    check("new vector strokes and shapes survive SVG reload",loaded && loadedStrokes==5 && loaded->nominalSize()==QSize(842,595));
    bool transformedReload=false;
    if(loaded) for(auto item:loaded->items()) if(item->type()==UBGraphicsStrokesGroup::Type)
        transformedReload |= QLineF(item->sceneBoundingRect().topLeft(),circleBounds.topLeft()).length()<0.1 && !item->transform().isIdentity();
    check("transformed shape and physical A4 size survive reload",transformedReload && loaded->classroomPaperPoints.width()>841.8);
    for(int orientation=0;orientation<2;++orientation) for(int paper=0;paper<3;++paper) {
        const int previous=board->activeSceneIndex();
        ui->createBlankPage(true,orientation==1,paper); scene=board->activeScene();
        check("template inserted before current page with requested A4 size",board->activeSceneIndex()==previous && scene->nominalSize()==(orientation ? QSize(842,595):QSize(595,842)));
    }
    UBPersistenceManager::persistenceManager()->waitForPendingSaves();
    const auto retained=UBSvgSubsetAdaptor::loadScene(board->selectedDocument(),7);
    int retainedStrokes=0; if(retained) for(auto item:retained->items()) if(item->type()==UBGraphicsStrokesGroup::Type) ++retainedStrokes;
    check("inserting before preserves original annotated page on disk",retainedStrokes==5);
    drawing->setStylusTool(UBStylusTool::Selector);
    smallLasso(QRectF(-100,-100,200,100));
    check("empty page lasso can capture without editable selection",scene->selectedItems().isEmpty() && !ui->captureLasso(false).isNull());
    ui->captureSelection(UBPDFBoardInterface::CaptureDestination::CurrentPage);
    check("captured page image pasted as selectable object",!scene->isEmpty());
    board->persistCurrentScene(true); UBPersistenceManager::persistenceManager()->waitForPendingSaves();
    UBExportFullPDF pdf;
    check("classroom document exports to PDF",pdf.persistsDocument(board->selectedDocument(),directory+"/classroom-tools.pdf"));
    UBApplication::mainWindow->grab().save(directory+"/classroom-ui.png");
    ui->createBlankPage(false,true,2); scene=board->activeScene();
    const auto paper=scene->classroomPageRect();
    drawing->setStylusTool(UBStylusTool::Pen); style->setCurrentIndex(1);
    const auto outside=QPointF(paper.right()+15,0);
    drag(outside,outside+QPointF(0,50));
    check("outside-page press cannot create dashed ink",countStrokes()==0);
    stroke(outside,outside+QPointF(0,50));
    check("native ink input rejects outside-page press",countStrokes()==0);
    drawing->setStylusTool(UBStylusTool::Pen); style->setCurrentIndex(1);
    drag(QPointF(paper.right()-50,0),QPointF(paper.right()+30,0));
    bool clipped=countStrokes()==1;
    for(auto item:scene->items()) if(auto polygon=dynamic_cast<UBGraphicsPolygonItem*>(item)) clipped &= paper.adjusted(-0.1,-0.1,0.1,0.1).contains(polygon->sceneBoundingRect());
    check("cross-edge dashed stroke is clipped to paper",clipped);
    stroke(QPointF(paper.right()-50,80),QPointF(paper.right()+30,80));
    bool solidClipped=countStrokes()==2;
    for(auto item:scene->items()) if(auto polygon=dynamic_cast<UBGraphicsPolygonItem*>(item)) solidClipped &= paper.adjusted(-0.1,-0.1,0.1,0.1).contains(polygon->sceneBoundingRect());
    check("native solid stroke is clipped at paper edge",solidClipped);
    drawing->setStylusTool(UBStylusTool::Selector);
    drag(outside,outside+QPointF(0,50));
    check("outside-page lasso cannot select content",scene->selectedItems().isEmpty());
    drawing->setStylusTool(UBStylusTool::Eraser);
    const int beforeErase=UBApplication::undoStack->index();
    drag(outside,outside+QPointF(0,50));
    check("outside-page eraser cannot modify ink",UBApplication::undoStack->index()==beforeErase);
    drawing->setStylusTool(UBStylusTool::Pen);
    check("export bounds remain fixed paper size",scene->normalizedSceneRect()==paper);
    QImage paperImage(1000,750,QImage::Format_ARGB32); paperImage.fill(Qt::transparent);
    QPainter paperPainter(&paperImage);
    const QRectF area=paper.adjusted(-60,-60,60,60);
    scene->render(&paperPainter,QRectF(0,0,1000,750),area,Qt::IgnoreAspectRatio); paperPainter.end();
    check("grid ends at paper and outside is approved linen gray",paperImage.pixelColor(5,5)==QColor("#d3cec2"));
    paperImage.save(directory+"/finite-paper.png");
    board->zoomRestore();
    board->handScroll(100000, -100000);
    auto visiblePaper = [&] { return view->mapToScene(view->viewport()->rect()).boundingRect(); };
    const auto documentPaper=board->continuousDocumentRect();
    check("fit pages allow bounded half-sheet horizontal movement",qAbs(qAbs(visiblePaper().center().x()-documentPaper.center().x())-paper.width()/2.)<2.);
    board->zoom(3.,paper.center());
    board->handScroll(100000,100000);
    auto visibleBounds=visiblePaper();
    const QPointF panMargins(paper.width()/2.+2,paper.height()/2.+2);
    check("zoomed pan stops at top and left paper margin",visibleBounds.left()>=documentPaper.left()-panMargins.x() && visibleBounds.top()>=documentPaper.top()-panMargins.y());
    board->handScroll(-200000,-200000);
    visibleBounds=visiblePaper();
    check("zoomed pan stops at bottom and right paper margin",visibleBounds.right()<=documentPaper.right()+panMargins.x() && visibleBounds.bottom()<=documentPaper.bottom()+panMargins.y());
    view->horizontalScrollBar()->setValue(view->horizontalScrollBar()->maximum());
    view->verticalScrollBar()->setValue(view->verticalScrollBar()->maximum());
    visibleBounds=visiblePaper();
    check("scrollbar scrolling remains within paper",visibleBounds.right()<=documentPaper.right()+panMargins.x() && visibleBounds.bottom()<=documentPaper.bottom()+panMargins.y() && visibleBounds.left()>=documentPaper.left()-panMargins.x() && visibleBounds.top()>=documentPaper.top()-panMargins.y());
    board->zoom(0.0001,paper.bottomRight());
    check("zoom out stops at fit paper",qAbs(board->currentZoom()-1.)<0.01);
    board->centerOn(QPointF(100000,100000));
    check("restored off-page center is constrained",visiblePaper().bottom()<=documentPaper.bottom()+paper.height()/2.+qMax(0.,(visiblePaper().height()-documentPaper.height())/2.)+2.);

    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    UBApplication::mainWindow->grab().save(directory+"/revised-toolbar.png");
    QFile sample(qEnvironmentVariable("PDFBOARD_REFERENCE_PDF"));
    if(sample.exists()) {
        // Unique import name avoids the interactive replace dialog on repeated runs.
        const auto sampleCopy=directory+"/reference-"+QUuid::createUuid().toString(QUuid::WithoutBraces)+".pdf";
        sample.copy(sampleCopy);
        auto sampleDoc=UBDocumentManager::documentManager()->importFile(QFile(sampleCopy),"");
        check("reference PDF imported",sampleDoc && sampleDoc->pageCount()==67);
        if(sampleDoc) {
            board->setActiveDocumentScene(sampleDoc,0,true,true); scene=board->activeScene(); board->zoomRestore();
            const auto firstPage=scene;
            const auto importedSize=scene->sceneSizeF();
            check("PDF source page bypasses A4 normalization", !scene->normalizeEmptyClassroomPage() && scene->sceneSizeF()==importedSize && !scene->classroomPaperPoints.isValid());

            const auto page0=board->continuousPageRect(0);
            const auto page1=board->continuousPageRect(1);
            check("continuous PDF pages have a narrow gap",qAbs(page1.top()-page0.bottom()-24.)<0.01);
            board->zoom(1.5,QPointF());
            const auto sharedScale=view->transform().m11();
            board->setActiveDocumentScene(1);
            check("next page retains global zoom",qAbs(view->transform().m11()-sharedScale)<0.001);
            board->setActiveDocumentScene(0);
            check("returning page retains global zoom",qAbs(view->transform().m11()-sharedScale)<0.001);
            board->zoomRestore();
            board->handScroll(0,-(page0.height()/2.+12.)*view->transform().m11());
            const auto screenPointBefore=view->mapFromScene(board->continuousPageRect(1).center());
            board->activateContinuousPage(1);
            const auto screenPointAfter=view->mapFromScene(board->continuousPageRect(1).center());
            check("activating adjacent page preserves viewport position",QLineF(screenPointBefore,screenPointAfter).length()<3.);
            scene=board->activeScene();
            check("page activation maps input to adjacent page",scene!=firstPage && board->continuousPageAt(scene->classroomPageRect().center())==1);
            const auto secondPage=scene;
            auto pageStrokeCount=[](const std::shared_ptr<UBGraphicsScene>& page) { int count=0; for(auto item:page->items()) if(item->type()==UBGraphicsStrokesGroup::Type) ++count; return count; };
            const int secondBefore=pageStrokeCount(secondPage);
            drawing->setStylusTool(UBStylusTool::Pen);
            stroke(QPointF(-70,0),QPointF(70,0));
            const int undoAfterSecond=UBApplication::undoStack->index();
            board->setActiveDocumentScene(0); scene=board->activeScene();
            check("cross-page navigation preserves undo history",UBApplication::undoStack->index()==undoAfterSecond);
            UBApplication::undoStack->undo();
            check("cross-page undo removes ink from its original page",pageStrokeCount(secondPage)==secondBefore);
            UBApplication::undoStack->redo();
            board->persistCurrentScene(false,true);
            UBPersistenceManager::persistenceManager()->waitForPendingSaves();
            auto reloadedSecond=UBSvgSubsetAdaptor::loadScene(sampleDoc,1);
            check("inactive page changes persist",reloadedSecond && pageStrokeCount(reloadedSecond)==secondBefore+1);
            board->zoomRestore();
            board->handScroll(0,-(page0.height()/2.+12.)*view->transform().m11());
            // Snapshot includes bottom of page 1 and top of page 2, with both rendered at one scale.
            UBApplication::mainWindow->grab().save(directory+"/continuous-pages.png");
            const auto adjacentPoint=board->continuousPageRect(1).topLeft()+QPointF(200,80);
            const auto adjacentPixel=view->mapFromScene(adjacentPoint);
            auto pixelMouse=[&](QEvent::Type type,QPoint point,Qt::MouseButton button=Qt::LeftButton) {
                QMouseEvent event(type,QPointF(point),QPointF(view->viewport()->mapToGlobal(point)),type==QEvent::MouseMove ? Qt::NoButton : button,type==QEvent::MouseButtonRelease ? Qt::NoButton : button,Qt::NoModifier);
                QApplication::sendEvent(view->viewport(),&event);
            };
            drawing->setStylusTool(UBStylusTool::Pen);
            const int beforeAdjacentInk=pageStrokeCount(secondPage);
            pixelMouse(QEvent::MouseButtonPress,adjacentPixel);
            pixelMouse(QEvent::MouseMove,adjacentPixel+QPoint(60,20));
            pixelMouse(QEvent::MouseButtonRelease,adjacentPixel+QPoint(60,20));
            check("drawing on visible adjacent page activates and edits that page",board->activeSceneIndex()==1 && pageStrokeCount(secondPage)==beforeAdjacentInk+1 && pageStrokeCount(firstPage)==0);
            UBApplication::undoStack->undo();
            const auto beforePan=view->mapToScene(view->viewport()->rect().center())+board->continuousPageOffset();
            const QPoint panPixel=view->viewport()->rect().center();
            pixelMouse(QEvent::MouseButtonPress,panPixel,Qt::MiddleButton);
            pixelMouse(QEvent::MouseMove,panPixel-QPoint(0,150),Qt::MiddleButton);
            pixelMouse(QEvent::MouseButtonRelease,panPixel-QPoint(0,150),Qt::MiddleButton);
            const auto afterPan=view->mapToScene(view->viewport()->rect().center())+board->continuousPageOffset();
            check("middle button pans continuously without writing",afterPan.y()>beforePan.y()+50 && pageStrokeCount(secondPage)==beforeAdjacentInk);
            UBApplication::mainWindow->actionHand->trigger();
            const auto handViewport = view->viewport()->size();
            const auto beforeHand=view->mapToScene(view->viewport()->rect().center())+board->continuousPageOffset();
            pixelMouse(QEvent::MouseButtonPress,panPixel);
            pixelMouse(QEvent::MouseMove,panPixel+QPoint(0,100));
            pixelMouse(QEvent::MouseButtonRelease,panPixel+QPoint(0,100));
            const auto afterHand=view->mapToScene(view->viewport()->rect().center())+board->continuousPageOffset();
            check("primary hand tool pans with left button without writing", drawing->stylusTool()==UBStylusTool::Hand && afterHand.y()<beforeHand.y()-30 && pageStrokeCount(secondPage)==beforeAdjacentInk);
            UBApplication::mainWindow->actionPen->trigger(); QApplication::processEvents();
            check("hand to pen restores writing tool without viewport resize", drawing->stylusTool()==UBStylusTool::Pen && view->viewport()->size()==handViewport);

            board->setActiveDocumentScene(0); scene=board->activeScene(); board->zoomRestore();
            drawing->setStylusTool(UBStylusTool::Selector);
            QRectF crop=scene->backgroundObject()->sceneBoundingRect();
            crop.adjust(20,20,-20,-crop.height()*0.65);
            smallLasso(crop);
            const auto original=ui->captureLasso(false);
            check("PDF-only lasso captures original page without editable ink",scene->selectedItems().isEmpty() && !original.isNull());
            original.save(directory+"/reference-question.png");
            drawing->setStylusTool(UBStylusTool::Line); shape->setCurrentIndex(0); style->setCurrentIndex(1);
            drag(crop.center()-QPointF(100,0),crop.center()+QPointF(100,0));
            const auto annotated=ui->captureLasso(true);
            check("PDF capture annotation toggle preserves original",annotated!=original && ui->captureLasso(false)==original);
            annotated.save(directory+"/reference-annotated-question.png");
            auto clearPage = UBApplication::mainWindow->findChild<QAction*>("clearPageAnnotations");
            auto originalBackground = scene->backgroundObject();
            const auto beforeClearCount = UBApplication::undoStack->count();
            clearPage->trigger();
            check("clear annotations retains PDF background and clears ink", scene->backgroundObject() == originalBackground && originalBackground && ui->captureLasso(true) == original);
            check("clear annotations is one undo operation", UBApplication::undoStack->count() == beforeClearCount + 1);
            UBApplication::undoStack->undo();
            check("undo clear restores annotated PDF", ui->captureLasso(true) == annotated);
            UBApplication::undoStack->redo();
            check("redo clear removes annotations again", ui->captureLasso(true) == original);
            UBApplication::undoStack->undo();
            auto pageToggle = UBApplication::mainWindow->findChild<QAction*>("togglePageThumbnails");
            auto pagePanel = board->paletteManager()->leftPalette();
            pageToggle->setChecked(false);
            pageToggle->trigger(); QApplication::processEvents();
            check("one toolbar click expands usable page thumbnails", pagePanel->isVisible() && pagePanel->width() >= 220 && pagePanel->height() >= 300);
            bool tabsHidden = true;
            for (auto tab : UBApplication::mainWindow->findChildren<UBTabDockPalette*>())
                if (tab->isVisible()) tabsHidden = false;
            check("legacy dock tab stays hidden", tabsHidden);
            UBApplication::mainWindow->grab().save(directory+"/page-panel-refresh.png");
            pageToggle->trigger(); QApplication::processEvents();
            check("second toolbar click closes page thumbnails", !pagePanel->isVisible());

            ui->createBlankPage(false,true,0); scene=board->activeScene();
            scene->addPixmap(QPixmap::fromImage(annotated),nullptr,QPointF(),qMin(700./annotated.width(),350./annotated.height()),false);
            board->persistCurrentScene(false,true); UBPersistenceManager::persistenceManager()->waitForPendingSaves();
            check("mixed PDF and inserted A4 page export",pdf.persistsDocument(sampleDoc,directory+"/reference-with-insert.pdf") && !pdf.usedRasterFallback() && sampleDoc->pageCount()==68);
        }
    }
    for(const auto& name:{QString("algebra"),QString("geometry")}) {
        const QString sample="D:/PDFBoard/tmp/cjk/"+name+".pdf";
        if(!QFileInfo::exists(sample)) {
            skipped.append(QJsonObject{{"check","CJK private sample "+name},{"reason","Local private PDF sample is absent; rendering and export coverage not executed"}});
            continue;
        }
        XPDFRenderer renderer(sample,false);
        check(("CJK sample opens "+name).toUtf8().constData(),renderer.isValid());
        if(renderer.isValid()) {
            check(("CJK sample page count "+name).toUtf8().constData(),renderer.pageCount()==(name=="algebra"?10:49));
            bool rendered=true;
            for(int page=1;page<=renderer.pageCount();++page) {
                auto size=renderer.pageSizeF(page).toSize();QImage raster(size,QImage::Format_RGB32);raster.fill(Qt::white);
                QPainter painter(&raster);renderer.render(&painter,page,false);painter.end();
                int dark=0;for(int y=0;y<raster.height();y+=4)for(int x=0;x<raster.width();x+=4)if(qGray(raster.pixel(x,y))<100)++dark;
                rendered &= dark>50;
                if(page==1) {
                    int titleInk=0;
                    for(int y=size.height()*.14;y<size.height()*.18;++y)for(int x=size.width()*.2;x<size.width()*.8;++x)if(qGray(raster.pixel(x,y))<80)++titleInk;
                    check(("CJK embedded Chinese title renders "+name).toUtf8().constData(),titleInk>150);
                    raster.save(directory+"/cjk-"+name+".png");
                }
                if(page==1 || page==(renderer.pageCount()+1)/2 || page==renderer.pageCount()) raster.save(directory+"/cjk-"+name+"-page-"+QString::number(page)+".png");
            }
            check(("CJK every page renders "+name).toUtf8().constData(),rendered);
            const auto copy=directory+"/cjk-import-"+QUuid::createUuid().toString(QUuid::WithoutBraces)+".pdf";
            QFile::copy("D:/PDFBoard/tmp/cjk/"+name+".pdf",copy);
            auto imported=UBDocumentManager::documentManager()->importFile(QFile(copy),"");
            check(("CJK lecture imports "+name).toUtf8().constData(),imported && imported->pageCount()==renderer.pageCount());
            if(imported) {
                board->setActiveDocumentScene(imported,0,true,true);scene=board->activeScene();
                QPainterPath mark;mark.moveTo(-200,-200);mark.lineTo(-200,-150);scene->addClassroomPath(mark,QPen(Qt::blue,3));
                board->persistCurrentScene(false,true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();
                UBExportFullPDF exporter;check(("CJK annotated PDF export "+name).toUtf8().constData(),exporter.persistsDocument(imported,directory+"/cjk-"+name+"-annotated.pdf") && !exporter.usedRasterFallback());
            }
        }
    }
    runTouchIntegration(check);
    runClassroomTouchRevision(check);
    runHoldShapeIntegration(check);
    runShapeEditIntegration(check);
    drawing->setStylusTool(UBStylusTool::Pen);
    QApplication::processEvents();
    UBApplication::mainWindow->grab().save(directory+"/ui-refresh-pen.png");
    const auto penViewportSize = view->viewport()->size();
    drawing->setStylusTool(UBStylusTool::Eraser);
    QApplication::processEvents();
    UBApplication::mainWindow->grab().save(directory+"/ui-refresh-eraser.png");
    drawing->setStylusTool(UBStylusTool::Selector);
    QApplication::processEvents();
    UBApplication::mainWindow->grab().save(directory+"/ui-refresh-lasso.png");
    drawing->setStylusTool(UBStylusTool::Pointer);
    QApplication::processEvents();
    UBApplication::mainWindow->grab().save(directory+"/ui-refresh-laser.png");
    check(QString("switching pen to laser preserves viewport size (%1x%2 / %3x%4)").arg(penViewportSize.width()).arg(penViewportSize.height()).arg(view->viewport()->width()).arg(view->viewport()->height()).toUtf8().constData(), view->viewport()->size() == penViewportSize);
    drawing->setStylusTool(UBStylusTool::Pen);
    UBApplication::mainWindow->showNormal();
    UBApplication::mainWindow->resize(1280,800);
    QApplication::processEvents();
    UBApplication::mainWindow->grab().save(directory+"/ui-refresh-1280.png");
    auto checkDock = [&](int width,bool thumbnails) {
        auto window=UBApplication::mainWindow;
        window->resize(width,width>=1024?768:width>=800?600:480);QApplication::processEvents();
        QEventLoop layoutLoop;QTimer::singleShot(80,&layoutLoop,&QEventLoop::quit);layoutLoop.exec(QEventLoop::ExcludeUserInputEvents);
        auto primary=window->findChild<QToolBar*>("pdfBoardToolbar");
        auto floating=window->findChild<QToolBar*>("pdfBoardToolOptions");
        if(!floating->isVisible())qobject_cast<QToolButton*>(primary->widgetForAction(window->actionPen))->click();
        window->findChild<QAction*>("togglePageThumbnails")->setChecked(thumbnails);
        QApplication::processEvents();
        if(thumbnails)check("page browser does not overlap an open tool options panel",!floating->isVisible());
        bool visible=true;
        for(const char* name:{"pdfBoardFileTools","pdfBoardToolbar","pdfBoardPageTools","pdfBoardToolOptions"}) {
            if(width<800 && QString(name)=="pdfBoardToolOptions")continue;
            auto bar=window->findChild<QToolBar*>(name);
            visible &= bar!=nullptr;
            if(bar && !bar->isVisible())continue;
            if(bar) for(auto action:bar->actions()) if(action->isVisible() && !action->isSeparator()) {
                auto button=bar->widgetForAction(action);
                visible &= button && button->isVisible() && bar->rect().contains(button->geometry());
                if(width==800 && button && (!button->isVisible() || !bar->rect().contains(button->geometry())))
                    check(QString("narrow control geometry %1/%2: %3,%4 %5x%6 in %7x%8").arg(name).arg(action->objectName()).arg(button->x()).arg(button->y()).arg(button->width()).arg(button->height()).arg(bar->width()).arg(bar->height()).toUtf8().constData(),false);
            }
        }
        check(QString("classroom dock controls visible at %1 logical pixels").arg(width).toUtf8().constData(),visible && window->width()==width);
        auto dock=window->findChild<QToolBar*>("pdfBoardDock");
        const auto primaryTop=primary->mapTo(window,QPoint()).y();
        bool aligned=dock->height()==60;
        for(const char* name:{"pdfBoardFileTools","pdfBoardPageTools"}) {
            auto bar=window->findChild<QToolBar*>(name);
            if(bar->isVisible())aligned &= bar->mapTo(window,QPoint()).y()==primaryTop
                && window->rect().contains(QRect(bar->mapTo(window,QPoint()),bar->size()));
        }
        check(QString("primary tools remain in one bottom row at %1").arg(width).toUtf8().constData(),aligned);
        if(window->findChild<QAction*>("togglePageThumbnails")->isChecked()) {
            auto panel=board->paletteManager()->leftPalette();
            check("thumbnail overlay follows full viewport height",panel->height()==qMax(0,view->viewport()->height()-24));
            check("thumbnail overlay stays within canvas above bottom controls",view->viewport()->rect().contains(QRect(view->viewport()->mapFromGlobal(panel->mapToGlobal(QPoint())),panel->size())));
        }
        auto pageBar=window->findChild<QToolBar*>("pdfBoardPageTools");
        for(const char* actionName:{"insertClassroomPage","fitPage","fitWidth"}) {
            auto action=window->findChild<QAction*>(actionName);
            auto button=pageBar->widgetForAction(action);
            auto overflow=window->findChild<QMenu*>("classroomOverflowMenu");
            check("page controls stay exposed or reachable through more",(button && button->isVisible() && pageBar->rect().contains(button->geometry())) || (overflow && overflow->actions().contains(action)));
        }
        check("minimize is only in file menu",!window->findChild<QToolBar*>("pdfBoardFileTools")->actions().contains(window->findChild<QAction*>("minimizePDFBoard")) && window->findChild<QMenu*>("pdfBoardFileMenu")->actions().contains(window->findChild<QAction*>("minimizePDFBoard")));
        for(const char* name:{"leftPageNavigation","rightPageNavigation"}) {
            auto pager=window->findChild<QWidget*>(name);
            bool navigation=pager && pager->isVisible();
            if(pager) {
                const auto buttons=pager->findChildren<QToolButton*>();
                navigation &= buttons.size()==2 && buttons[0]->defaultAction()==window->actionBack && buttons[1]->defaultAction()==window->actionForward;
            }
            check("both edge pagers expose shared previous and next actions",navigation);
        }
        window->grab().save(directory+QString("/dock-%1.png").arg(width));
    };
    auto thumbnailToggle=UBApplication::mainWindow->findChild<QAction*>("togglePageThumbnails");
    for(bool thumbnails:{false,true}) {
        thumbnailToggle->setChecked(thumbnails);QApplication::processEvents();
        checkDock(1280,thumbnails);checkDock(1024,thumbnails);checkDock(800,thumbnails);checkDock(640,thumbnails);checkDock(1280,thumbnails);
    }
    thumbnailToggle->setChecked(false);QApplication::processEvents();
    {
        auto window=UBApplication::mainWindow;
        auto pageBar=window->findChild<QToolBar*>("pdfBoardPageTools");
        auto fileBar=window->findChild<QToolBar*>("pdfBoardFileTools");
        auto primary=window->findChild<QToolBar*>("pdfBoardToolbar");
        auto overflow=window->findChild<QMenu*>("classroomOverflowMenu");
        bool reachable=true,stable=true,aligned=true;int collapsed=0;
        // Exercise both sides of every transition, including widths below the
        // advertised minimum as a stress test rather than a support promise.
        for(int width=800;width>=480;--width) {
            window->resize(width,480);QApplication::processEvents();
            const auto first=overflow->actions();
            window->resize(width+1,480);QApplication::processEvents();
            window->resize(width,480);QApplication::processEvents();
            stable &= first==overflow->actions();
            if(!first.isEmpty())++collapsed;
            for(const char* name:{"insertClassroomPage","fitPage","fitWidth","togglePageThumbnails"}) {
                auto action=window->findChild<QAction*>(name);
                auto bar=action==thumbnailToggle?fileBar:pageBar;
                auto button=bar->widgetForAction(action);
                reachable &= overflow->actions().contains(action) || (button && button->isVisible() && bar->rect().contains(button->geometry()));
            }
            if(width>=640) {
                QRect previous;
                for(auto bar:{fileBar,primary,pageBar}) {
                    const QRect bounds(bar->mapTo(window,QPoint()),bar->size());
                    aligned &= window->rect().contains(bounds) && (previous.isNull() || (!previous.intersects(bounds) && previous.top()==bounds.top()));
                    previous=bounds;
                }
            }
        }
        check("narrow toolbar exercises overflow and keeps auxiliary actions reachable",collapsed>0 && reachable);
        check("toolbar collapse thresholds are stable when resizing both ways",stable);
        check("supported narrow toolbar groups never overlap or wrap",aligned);
        if(!overflow->actions().isEmpty()) {
            const qreal zoom=board->currentZoom();
            overflow->popup(window->mapToGlobal(QPoint(window->width()-overflow->sizeHint().width(),window->height()-overflow->sizeHint().height()-60)));
            QApplication::processEvents();
            check("more popup stays on screen",overflow->screen()->availableGeometry().contains(overflow->frameGeometry()));
            window->grab().save(directory+"/toolbar-overflow.png");overflow->hide();
            check("opening more preserves canvas zoom",board->currentZoom()==zoom);
        }
        window->resize(1280,768);QApplication::processEvents();
        check("wide toolbar restores all auxiliary actions",overflow->actions().isEmpty() && fileBar->actions().contains(thumbnailToggle) && pageBar->actions().size()==4);
        thumbnailToggle->setChecked(true);QApplication::processEvents();
        auto restored=pageBar->widgetForAction(window->findChild<QAction*>("fitPage"));
        QMetaObject::invokeMethod(restored,"pressed",Qt::DirectConnection);
        check("restored toolbar button preserves focus and press dismissal",restored->focusPolicy()==Qt::StrongFocus && !thumbnailToggle->isChecked());
    }
    for(int windowWidth:{1280,1024}) {
        UBApplication::mainWindow->resize(windowWidth,800);
        QApplication::processEvents();
        auto settle=[] {QEventLoop loop;QTimer::singleShot(35,&loop,&QEventLoop::quit);loop.exec(QEventLoop::ExcludeUserInputEvents);};
        settle();
        for(int mode=0;mode<3;++mode) {
            if(mode==0)board->zoomRestore();
            else if(mode==1)board->zoomToWidth();
            else board->zoom(2,QPointF());
            settle();
            const auto baselineSize=view->viewport()->size();const auto baselineTransform=view->viewportTransform();
            auto bar=UBApplication::mainWindow->findChild<QToolBar*>("pdfBoardToolbar");
            for(auto action:{UBApplication::mainWindow->actionHand,UBApplication::mainWindow->actionSelector,UBApplication::mainWindow->actionPen,UBApplication::mainWindow->actionEraser,UBApplication::mainWindow->actionPointer}) {
                auto button=qobject_cast<QToolButton*>(bar->widgetForAction(action));
                auto local=QPointF(button->rect().center()),global=QPointF(button->mapToGlobal(local.toPoint()));
                QMouseEvent press(QEvent::MouseButtonPress,local,global,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(button,&press);settle();
                bool stable=view->viewport()->size()==baselineSize && view->viewportTransform()==baselineTransform;
                QMouseEvent release(QEvent::MouseButtonRelease,local,global,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);QApplication::sendEvent(button,&release);settle();
                stable &= view->viewport()->size()==baselineSize && view->viewportTransform()==baselineTransform;
                check(QString("tool press/release preserves viewport and transform: %1 width %2 mode %3").arg(action->text()).arg(windowWidth).arg(mode).toUtf8().constData(),stable);
            }
        }
    }
    UBApplication::mainWindow->resize(1280,800);drawing->setStylusTool(UBStylusTool::Pen);QApplication::processEvents();

    {
        auto window=UBApplication::mainWindow;
        auto primary=window->findChild<QToolBar*>("pdfBoardToolbar");
        auto floating=window->findChild<QToolBar*>("pdfBoardToolOptions");
        auto pin=window->findChild<QAction*>("pinToolOptions");pin->setChecked(false);
        auto penButton=qobject_cast<QToolButton*>(primary->widgetForAction(window->actionPen));
        auto settle=[] {QEventLoop loop;QTimer::singleShot(35,&loop,&QEventLoop::quit);loop.exec(QEventLoop::ExcludeUserInputEvents);};
        auto doc=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(doc);board->zoomRestore();
        scene=board->activeScene();drawing->setStylusTool(UBStylusTool::Pen);settle();
        if(!floating->isVisible())penButton->click();settle();
        const auto viewportSize=view->viewport()->size();const auto transform=view->viewportTransform();
        auto dock=window->findChild<QToolBar*>("pdfBoardDock");
        check("floating options reserve no space in dock",dock->height()==60 && floating->parentWidget()==window);
        check("floating options fit inside canvas",view->viewport()->rect().contains(QRect(view->viewport()->mapFromGlobal(floating->mapToGlobal(QPoint())),floating->size())));
        penButton->click();settle();check("clicking current pen closes options without moving page",!floating->isVisible() && view->viewport()->size()==viewportSize && view->viewportTransform()==transform);
        penButton->click();settle();check("clicking current pen reopens options without moving page",floating->isVisible() && view->viewportTransform()==transform);
        thumbnailToggle->setChecked(true);settle();
        check("thumbnail overlay preserves viewport and transform",view->viewport()->size()==viewportSize && view->viewportTransform()==transform && board->paletteManager()->leftPalette()->height()<view->viewport()->height());
        style->setCurrentIndex(1);const int undo=UBApplication::undoStack->index();
        mouse(QEvent::MouseButtonPress,QPointF(-100,0));
        check("first pen press dismisses options and thumbnails and begins ink",!floating->isVisible() && !thumbnailToggle->isChecked() && !board->paletteManager()->leftPalette()->isVisible() && view->classroomGestureActive());
        mouse(QEvent::MouseMove,QPointF(100,0));mouse(QEvent::MouseButtonRelease,QPointF(100,0));settle();
        check("first stroke after dismissal is committed",UBApplication::undoStack->index()==undo+1 && countStrokes()==1 && view->viewportTransform()==transform);
        penButton->click();pin->setChecked(true);settle();
        mouse(QEvent::MouseButtonPress,QPointF(-100,40));mouse(QEvent::MouseMove,QPointF(100,40));mouse(QEvent::MouseButtonRelease,QPointF(100,40));settle();
        check("pinned options remain visible while writing",floating->isVisible() && countStrokes()==2 && view->viewportTransform()==transform);
        pin->setChecked(false);penButton->click();settle();
        const QPointF underPanel=view->mapToScene(view->viewport()->mapFromGlobal(floating->mapToGlobal(floating->rect().center())));
        auto receiver=view->viewport()->childAt(view->viewport()->mapFromGlobal(floating->mapToGlobal(floating->rect().center())));
        check("hidden floating panel cannot intercept canvas input",!receiver || (receiver!=floating && !floating->isAncestorOf(receiver)));
        mouse(QEvent::MouseButtonPress,underPanel);mouse(QEvent::MouseMove,underPanel+QPointF(20,0));mouse(QEvent::MouseButtonRelease,underPanel+QPointF(20,0));settle();
        if(!floating->isVisible())penButton->click();settle();
        const int beforeTouch=countStrokes();
        QPointingDevice device("Floating panel touch",93847,QInputDevice::DeviceType::TouchScreen,QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position,10,0);
        auto tp=[&](QEventPoint::State state,QPointF scenePoint){QPointF pixel=view->mapFromScene(scenePoint);return QEventPoint(1,state,pixel,QPointF(view->viewport()->mapToGlobal(pixel.toPoint())));};
        QTouchEvent begin(QEvent::TouchBegin,&device,Qt::NoModifier,{tp(QEventPoint::State::Pressed,QPointF(-80,100))});QApplication::sendEvent(view->viewport(),&begin);
        check("finger press dismisses floating options without consuming input",!floating->isVisible() && view->classroomGestureActive());
        QTouchEvent move(QEvent::TouchUpdate,&device,Qt::NoModifier,{tp(QEventPoint::State::Updated,QPointF(80,100))});QApplication::sendEvent(view->viewport(),&move);
        QTouchEvent end(QEvent::TouchEnd,&device,Qt::NoModifier,{tp(QEventPoint::State::Released,QPointF(80,100))});QApplication::sendEvent(view->viewport(),&end);settle();
        check("first touch stroke commits without viewport change",countStrokes()==beforeTouch+1 && view->viewportTransform()==transform);
        auto selectButton=qobject_cast<QToolButton*>(primary->widgetForAction(window->actionSelector));selectButton->click();settle();
        check("lasso without selection keeps options hidden",!floating->isVisible());
        for(auto item:scene->items())if(item->type()==UBGraphicsStrokesGroup::Type){item->setSelected(true);break;}
        settle();check("lasso selection reveals floating actions",floating->isVisible());
        scene->deselectAllItems();settle();check("clearing selection hides floating actions",!floating->isVisible());
        penButton->click();settle();window->grab().save(directory+"/floating-options.png");
    }
    runFloatingTouchIntegration(check);
    shape->showPopup(); QApplication::processEvents();
    shape->view()->window()->grab().save(directory+"/shape-popup-refresh.png");
    shape->hidePopup();
    QTimer::singleShot(100, [directory] {
        if (auto dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) {
            dialog->grab().save(directory+"/insert-dialog-refresh.png");
            for (auto combo : dialog->findChildren<QComboBox*>()) {
                if (combo->itemText(0).contains(QStringLiteral("A4"))) {
                    combo->showPopup(); QApplication::processEvents();
                    combo->view()->window()->grab().save(directory+"/paper-popup-refresh.png");
                    combo->hidePopup();
                }
            }
            dialog->reject();
        }
    });
    ui->showInsertPageDialog();

    if(auto pages=UBApplication::mainWindow->findChild<QAction*>("togglePageThumbnails")) {
        const bool wasOpen=pages->isChecked();pages->setChecked(true);
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        UBApplication::mainWindow->grab().save(directory+"/paper-study-thumbnails.png");
        pages->setChecked(wasOpen);
    }
    if(auto menu=UBApplication::mainWindow->findChild<QMenu*>("pdfBoardFileMenu")) {
        menu->popup(UBApplication::mainWindow->mapToGlobal(QPoint(20,100)));
        menu->setActiveAction(nullptr);QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        const QImage shot=menu->grab().toImage();shot.save(directory+"/paper-study-file-menu.png");
        check("file menu visual capture is actual expanded menu",shot.width()>200 && shot.height()>200);
        // Last QAction is a collapsed trailing separator, not a menu row.
        const QRect row=menu->actionGeometry(menu->actions().first());
        check("file menu rows do not inherit legacy gray background",shot.pixelColor(qRound((row.right()-12)*shot.devicePixelRatio()),qRound(row.center().y()*shot.devicePixelRatio()))==QColor("#faf9f5"));
        if(auto submenu=UBApplication::mainWindow->findChild<QMenu*>("pdfBoardViewMenu")) {
            submenu->popup(menu->mapToGlobal(QPoint(menu->width(),80)));
            QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
            submenu->grab().save(directory+"/paper-study-view-menu.png");submenu->hide();
        }
        menu->hide();
    }

    // Visual specimen of the real Qt controls; no production UI or data changes.
    {
        QDialog specimen; specimen.setWindowTitle(QStringLiteral("纸感书房 · 控件材质"));
        specimen.setStyleSheet(PDFBoardTheme::controls()); specimen.resize(460,340);
        QVBoxLayout layout(&specimen); layout.setContentsMargins(24,24,24,24);layout.setSpacing(16);
        QComboBox combo;combo.addItems({QStringLiteral("A4 横版"),QStringLiteral("A4 竖版")});PDFBoardTheme::polishCombo(&combo);layout.addWidget(&combo);
        QSlider slider(Qt::Horizontal);slider.setValue(55);slider.setMinimumHeight(44);layout.addWidget(&slider);
        QScrollBar scroll(Qt::Horizontal);scroll.setRange(0,100);scroll.setPageStep(35);scroll.setValue(30);layout.addWidget(&scroll);
        QCheckBox checkbox(QStringLiteral("包含批注"));checkbox.setChecked(true);layout.addWidget(&checkbox);
        QPushButton confirm(QStringLiteral("插入空白页"));confirm.setObjectName("primaryAction");layout.addWidget(&confirm);
        QPushButton disabled(QStringLiteral("不可用状态"));disabled.setEnabled(false);layout.addWidget(&disabled);
        specimen.show();QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        specimen.grab().save(directory+"/paper-study-controls.png");specimen.hide();
    }



    // Exercise the actual thumbnail buttons, including mutations after event dispatch.
    {
        auto document=UBDocument::getDocument(board->selectedDocument());
        auto thumbs=document->thumbnailScene();
        auto clickThumbnail=[&](int index,int action) {
            auto item=thumbs->thumbnailAt(index);item->setSelected(true);
            QGraphicsSceneMouseEvent press(QEvent::GraphicsSceneMousePress);
            press.setButton(Qt::LeftButton);press.setButtons(Qt::LeftButton);
            press.setPos(item->classroomActionRect(action).center());press.setScenePos(item->mapToScene(press.pos()));
            thumbs->sendEvent(item,&press);
            QGraphicsSceneMouseEvent release(QEvent::GraphicsSceneMouseRelease);
            release.setButton(Qt::LeftButton);release.setButtons(Qt::NoButton);release.setPos(press.pos());release.setScenePos(press.scenePos());
            thumbs->sendEvent(item,&release);
            QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        };
        const int originalCount=board->selectedDocument()->pageCount();
        const int source=board->activeSceneIndex();
        const auto sourcePage=board->activeScene();
        auto strokes=[](std::shared_ptr<UBGraphicsScene> page) {int n=0;for(auto item:page->items())if(item->type()==UBGraphicsStrokesGroup::Type)++n;return n;};
        const int sourceInk=strokes(sourcePage);
        clickThumbnail(source,1);
        check("thumbnail copy inserts one page immediately after source",board->selectedDocument()->pageCount()==originalCount+1 && board->activeSceneIndex()==source+1);
        check("thumbnail copy preserves current ink and page size",strokes(board->activeScene())==sourceInk && board->activeScene()->nominalSize()==sourcePage->nominalSize());
        auto confirm=[&](bool accept) {
            QTimer::singleShot(100,[&,accept] {
                auto dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                if(!dialog)return;
                check("page deletion has modern explicit confirmation",dialog->objectName()=="deletePageConfirmation" && dialog->icon()==QMessageBox::NoIcon);
                dialog->grab().save(directory+"/delete-page-confirmation.png");
                for(auto button:dialog->buttons())if(dialog->buttonRole(button)==(accept?QMessageBox::DestructiveRole:QMessageBox::RejectRole)){button->click();break;}
            });
        };
        confirm(false);clickThumbnail(source+1,0);
        check("cancelling thumbnail delete leaves page intact",board->selectedDocument()->pageCount()==originalCount+1);
        confirm(true);clickThumbnail(source+1,0);
        check("thumbnail delete returns safely to a remaining page",board->selectedDocument()->pageCount()==originalCount && board->activeSceneIndex()<originalCount);
        auto pages=UBApplication::mainWindow->findChild<QAction*>("togglePageThumbnails");
        if(pages){pages->setChecked(true);QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);UBApplication::mainWindow->grab().save(directory+"/thumbnail-actions.png");pages->setChecked(false);}
        if(originalCount==1){clickThumbnail(0,0);check("last page cannot be deleted from thumbnail",board->selectedDocument()->pageCount()==1 && !QApplication::activeModalWidget());}
    }

    // Direct duplication only: no cross-page clipboard state.
    {
        auto doc=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(doc);board->zoomRestore();
        auto source=board->activeScene();
        drawing->setStylusTool(UBStylusTool::Selector);
        QPainterPath path;path.moveTo(-80,-20);path.lineTo(30,40);
        auto ink=source->addClassroomPath(path,QPen(Qt::red,6));
        QPixmap pixels(80,50);pixels.fill(Qt::blue);
        auto picture=source->addPixmap(pixels,nullptr,QPointF(60,40),1,false);
        picture->setRotation(25);picture->setOpacity(.6);ink->setRotation(-15);
        auto selectSource=[&]{source->deselectAllItems();ink->setSelected(true);picture->setSelected(true);source->updateSelectionFrame();};
        selectSource();
        QRectF original=ink->sceneBoundingRect().united(picture->sceneBoundingRect());
        for(qreal scale:{1.,2.,.5}) {
            QTransform t;t.scale(scale,scale);view->setTransform(t);
            const int before=UBApplication::undoStack->index();
            board->duplicateSelection();
            QRectF bounds;bool imageOk=false;
            for(auto item:source->selectedItems()) {
                bounds=bounds.united(item->sceneBoundingRect());
                if(auto image=dynamic_cast<UBGraphicsPixmapItem*>(item))imageOk=image->pixmap().toImage()==pixels.toImage() && qAbs(image->opacity()-.6)<.001;
            }
            check("mixed direct copy preserves image and opacity",imageOk);
            const auto offset=view->viewportTransform().map(bounds.center())-view->viewportTransform().map(original.center());
            check("copy offset is 12 logical pixels at every zoom",QLineF(offset,QPointF(12,12)).length()<.01);
            check("mixed copy is one undo entry",UBApplication::undoStack->index()==before+1);
            UBApplication::undoStack->undo();selectSource();
        }
        board->zoomRestore();selectSource();
        const int initial = UBApplication::undoStack->index();
        for (int kind=0; kind<3; ++kind) {
            auto mime=new QMimeData;
            if(kind==0)mime->setUrls({QUrl::fromLocalFile(directory+"/clipboard-sentinel.zip")});
            if(kind==1)mime->setText("clipboard sentinel");
            if(kind==2)mime->setImageData(pixels.toImage());
            QApplication::clipboard()->setMimeData(mime);
            const auto formats=mime->formats();
            QList<QByteArray> bytes;for(auto format:formats)bytes.append(mime->data(format));
            UBApplication::mainWindow->actionCut->trigger();
            UBApplication::mainWindow->actionPaste->trigger();
            check("canvas clipboard actions cannot remove or insert content",UBApplication::undoStack->index()==initial);
            board->duplicateSelection();
            bool unchanged=QApplication::clipboard()->mimeData()->formats()==formats;
            for(int i=0;i<formats.size();++i)unchanged &= QApplication::clipboard()->mimeData()->data(formats[i])==bytes[i];
            check("direct copy preserves file text and image clipboard",unchanged);
            UBApplication::undoStack->undo();selectSource();
        }
        board->duplicateSelection();
        check("only new mixed objects are selected",source->selectedItems().size()==2 && !ink->isSelected() && !picture->isSelected());
        board->duplicateSelection();
        check("repeated copies add one undo each",UBApplication::undoStack->index()==initial+2);
        board->persistCurrentScene(true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();
        auto loaded=UBSvgSubsetAdaptor::loadScene(doc,board->activeSceneIndex());
        int images=0;for(auto item:loaded->items())if(item->type()==UBGraphicsPixmapItem::Type)++images;
        check("duplicate images survive persistence",images==3);
        UBApplication::mainWindow->grab().save(directory+"/direct-copy.png");
        UBApplication::undoStack->undo();UBApplication::undoStack->undo();
        source->deselectAllItems();const int emptyBefore=UBApplication::undoStack->index();
        board->duplicateSelection();check("empty copy creates no undo",UBApplication::undoStack->index()==emptyBefore);
        selectSource();
        const int shortcutBefore=UBApplication::undoStack->index();
        UBApplication::mainWindow->actionCopy->trigger();
        check("existing copy action routes to direct duplicate",UBApplication::undoStack->index()==shortcutBefore+1);
        UBApplication::undoStack->undo();
        QLineEdit edit;edit.setText("native text");edit.selectAll();
        QKeyEvent cutText(QEvent::KeyPress,Qt::Key_X,Qt::ControlModifier);QApplication::sendEvent(&edit,&cutText);
        QKeyEvent pasteText(QEvent::KeyPress,Qt::Key_V,Qt::ControlModifier);QApplication::sendEvent(&edit,&pasteText);
        check("text input retains native cut and paste",edit.text()=="native text" && UBApplication::undoStack->index()==shortcutBefore);

    }
    runInkMaterialIntegration(check,directory);
    runSettingsIntegration(check,directory);
    runUpdateDialogIntegration(check,directory);
    runCaptureAndInkRegression(check,directory);

    runClassroomPolishIntegration(check,directory);

    // Confirm close has no side effects until Save succeeds or Discard is chosen.
    {
        auto ui=dynamic_cast<UBPDFBoardInterface*>(UBApplication::mainWindow->findChild<QObject*>("pdfBoardInterface"));
        auto fresh=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(fresh);
        auto choice=[&](QMessageBox::StandardButton answer){QTimer::singleShot(100,[&,answer]{
            auto dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            check("close prompt has exactly save discard cancel",dialog && dialog->objectName()=="closeSaveConfirmation" && dialog->standardButtons()==(QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel));
            if(dialog){dialog->grab().save(directory+"/close-save-confirmation.png");dialog->button(answer)->click();}
        });};
        choice(QMessageBox::Cancel);check("window close cancel keeps application open",!UBApplication::mainWindow->close());
        choice(QMessageBox::Cancel);UBApplication::mainWindow->actionQuit->trigger();check("menu quit cancel keeps window usable",UBApplication::mainWindow->isVisible());
        auto updater=UBApplication::mainWindow->findChild<UBUpdateController*>("pdfBoardUpdater");
        const auto transactionBefore=PDFUpdate::journal(QCoreApplication::applicationDirPath());
        UpdateDialogTestAccess::state(updater,false,true,PDFBOARD_UPDATE_SEQUENCE+1,QString(),QStringLiteral("测试更新已就绪"));
        choice(QMessageBox::Cancel);updater->installRequested();
        check("cancel update close keeps application open and resets request",UBApplication::mainWindow->isVisible() && !updater->wantsInstall());
        check("cancel update close does not start installation",PDFUpdate::journal(QCoreApplication::applicationDirPath())==transactionBefore && !QFileInfo::exists(PDFUpdate::work(QCoreApplication::applicationDirPath())+"/runner/PDFBoardUpdater.exe"));
        UpdateDialogTestAccess::state(updater,false,false,0,QString(),QStringLiteral("当前版本"));
        choice(QMessageBox::Discard);check("discard permits close without a save chooser",ui->confirmClose());
        QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs,true);
        choice(QMessageBox::Save);
        QTimer::singleShot(220,[&]{auto dialog=qobject_cast<QFileDialog*>(QApplication::activeModalWidget());check("close save asks for first PDF target",dialog!=nullptr);if(dialog)dialog->reject();});
        check("canceling save target cancels close",!ui->confirmClose());
        const QString target=directory+"/close-save-"+QDateTime::currentDateTime().toString("yyyyMMdd-hhmmsszzz")+".pdf";
        choice(QMessageBox::Save);
        QTimer targetChooser;targetChooser.setInterval(50);
        QObject::connect(&targetChooser,&QTimer::timeout,[&,target]{auto dialog=qobject_cast<QFileDialog*>(QApplication::activeModalWidget());if(dialog){targetChooser.stop();dialog->setDirectory(QFileInfo(target).absolutePath());if(auto name=dialog->findChild<QLineEdit*>("fileNameEdit"))name->setText(QFileInfo(target).fileName());else dialog->selectFile(target);QMetaObject::invokeMethod(dialog,"accept",Qt::DirectConnection);}});targetChooser.start();
        check("successful PDF save permits closing",ui->confirmClose() && QFileInfo(target).size()>8);targetChooser.stop();
        QFile::remove(target);QDir().mkdir(target); // Directory at target makes atomic replacement fail.
        choice(QMessageBox::Save);
        QTimer warningCloser;warningCloser.setInterval(50);QObject::connect(&warningCloser,&QTimer::timeout,[&]{auto dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());if(dialog && dialog->objectName()!="closeSaveConfirmation")dialog->accept();});warningCloser.start();
        check("failed PDF save cancels close",!ui->confirmClose());warningCloser.stop();QDir().rmdir(target);
        QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs,false);
        board->setActiveDocumentScene(UBPersistenceManager::persistenceManager()->createNewDocument());
    }

    // Exercise the only user-facing save route, including its atomic PDF writer.
    {
        QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs,true);
        const QString target=directory+"/manual-save-"+QDateTime::currentDateTime().toString("yyyyMMdd-hhmmsszzz")+".pdf";
        QTimer::singleShot(150,[&,target] {
            auto dialog=qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            check("manual save opens a file chooser",dialog!=nullptr);
            if(!dialog){QApplication::exit(2);return;}
            dialog->setDirectory(QFileInfo(target).absolutePath());
            if(auto filename=dialog->findChild<QLineEdit*>("fileNameEdit"))filename->setText(QFileInfo(target).fileName());
            else dialog->selectFile(target);
            QMetaObject::invokeMethod(dialog,"accept",Qt::DirectConnection);
        });
        auto save=UBApplication::mainWindow->findChild<QAction*>("saveAnnotatedPdf");
        if(save)save->trigger();
        QFile output(target);
        check("manual menu saves a permanent valid PDF",output.open(QIODevice::ReadOnly) && output.read(5)=="%PDF-");
        output.close();
        // A second save must reuse the chosen target, without opening another chooser.
        bool unexpectedDialog=false;QTimer saveGuard;saveGuard.setInterval(50);
        QObject::connect(&saveGuard,&QTimer::timeout,[&]{if(auto dialog=qobject_cast<QFileDialog*>(QApplication::activeModalWidget())){unexpectedDialog=true;dialog->reject();}});
        saveGuard.start();save->trigger();saveGuard.stop();
        check("repeat save reuses current PDF target",!unexpectedDialog && QFileInfo(target).size()>8);
        const auto copyTarget=target+".copy.pdf";
        QTimer::singleShot(120,[&,copyTarget]{auto dialog=qobject_cast<QFileDialog*>(QApplication::activeModalWidget());check("save as opens new target chooser",dialog!=nullptr);if(dialog){dialog->setDirectory(QFileInfo(copyTarget).absolutePath());if(auto name=dialog->findChild<QLineEdit*>("fileNameEdit"))name->setText(QFileInfo(copyTarget).fileName());else dialog->selectFile(copyTarget);QMetaObject::invokeMethod(dialog,"accept",Qt::DirectConnection);}});
        auto saveAs=UBApplication::mainWindow->findChild<QAction*>("saveAnnotatedPdfAs");check("file menu exposes save as",saveAs!=nullptr);if(saveAs)saveAs->trigger();
        check("save as preserves earlier file and writes second PDF",QFileInfo(target).size()>8 && QFileInfo(copyTarget).size()>8);
        QFile marker(directory+"/manual-save-path.txt");marker.open(QIODevice::WriteOnly);marker.write(target.toUtf8());
        QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs,false);
    }

    runPaperStyleIntegration(check,directory);
    // Both entry points must use the same panel and preserve cancel semantics.
    scene=board->activeScene();drawing->setStylusTool(UBStylusTool::Selector);
    smallLasso(QRectF(-100,-100,200,100));
    check("capture for new page is available",!ui->captureLasso(false).isNull());
    const int capturePageCount=board->selectedDocument()->pageCount();
    const auto captureSource=scene;
    QTimer::singleShot(100,[&]{if(auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()))dialog->reject();});
    ui->captureSelection(UBPDFBoardInterface::CaptureDestination::NewPage);
    check("cancel screenshot new page keeps original scene and page count",board->activeScene()==captureSource && board->selectedDocument()->pageCount()==capturePageCount);
    QTimer::singleShot(100,[&]{
        auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());
        check("screenshot new page shares button panel",dialog && dialog->objectName()=="insertPagePanel");if(!dialog)return;
        dialog->findChild<QButtonGroup*>("paperOrientation")->button(0)->click();
        dialog->findChild<QButtonGroup*>("paperTone")->button(2)->click();
        dialog->findChild<QButtonGroup*>("paperPattern")->button(2)->click();
        dialog->findChild<QPushButton*>("paperInsert")->click();
    });
    ui->captureSelection(UBPDFBoardInterface::CaptureDestination::NewPage);
    scene=board->activeScene();
    check("screenshot new page applies chosen paper",board->selectedDocument()->pageCount()==capturePageCount+1 && scene->nominalSize()==QSize(595,842) && scene->classroomPaperTone==2 && scene->pageBackground()==crossed);
    bool pastedCapture=false;for(auto item:scene->items())if(item->type()==UBGraphicsPixmapItem::Type)pastedCapture=true;
    check("screenshot is pasted into newly created page",pastedCapture);

    runCopyHardeningIntegration(check,directory);

    if(QCoreApplication::arguments().contains("--test-failed-shutdown"))
        check("intentional failure exercises normal test shutdown",false);
    integrationResult = passed ? 0 : 2;
    QFile report(directory + "/lasso-results.json");
    report.open(QIODevice::WriteOnly);
    report.write(QJsonDocument(QJsonObject{{"passed",passed},{"checks",checks},{"skipped",skipped}}).toJson());
    report.close();
    // Assertion failures must not bypass the real controller close sequence.
    // The outer test main preserves failure after complete application teardown.
    if(QCoreApplication::arguments().contains("--shutdown-after-tests")) {
        QTimer::singleShot(100,[]{if(auto dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))if(dialog->objectName()=="closeSaveConfirmation")dialog->button(QMessageBox::Discard)->click();});
        UBApplication::mainWindow->close();
    }
    else QApplication::exit(passed ? 0 : 2);
}

static void runUpdateCloseIntegration()
{
    const auto directory=QDir::cleanPath(UBSettings::userDataDirectory());
    if(!directory.endsWith("/lasso-test-data",Qt::CaseInsensitive)){QApplication::exit(3);return;}
    auto controller=UBApplication::mainWindow->findChild<UBUpdateController*>("pdfBoardUpdater");
    const auto root=QCoreApplication::applicationDirPath();
    bool passed=false;
    try {
        // Exercise the real close hook without depending on the queued startup timer.
        if(!qEnvironmentVariableIsSet("PDFBOARD_TEST_UPDATE_CLOSE"))
            QFile::remove(PDFUpdate::work(root)+"/health.json");
        const auto j=PDFUpdate::journal(root);
        passed=controller && controller->prepareClose();
        const auto h=QJsonDocument::fromJson(PDFUpdate::read(PDFUpdate::work(root)+"/health.json")).object();
        passed=passed && !j["token"].toString().isEmpty() && h["token"]==j["token"] && h["version"]==j["version"];
    } catch(const QString&) { passed=false; }
    QFile report(directory+"/update-close-results.json");report.open(QIODevice::WriteOnly);
    report.write(QJsonDocument(QJsonObject{{"passed",passed},{"synchronousCloseAcknowledgement",passed}}).toJson());report.close();
    if(!passed){QApplication::exit(2);return;}
    QTimer::singleShot(100,[]{if(auto dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))if(dialog->objectName()=="closeSaveConfirmation")dialog->button(QMessageBox::Discard)->click();});
    UBApplication::mainWindow->close();
}
// Included here after the application and widget declarations used by the probe.
#include "SessionStartupIntegration.h"

static void scheduleLassoIntegration() {
    if (!startupProbeMode.isEmpty()) { scheduleStartupProbe(); return; }
    if(QCoreApplication::arguments().contains("--test-update-close") || qEnvironmentVariableIsSet("PDFBOARD_TEST_UPDATE_CLOSE"))QTimer::singleShot(3000,runUpdateCloseIntegration);
    else QTimer::singleShot(3000, runLassoIntegration);
}
Q_COREAPP_STARTUP_FUNCTION(scheduleLassoIntegration)

#define main pdfboardApplicationMain
#include "../src/core/main.cpp"
#undef main

int main(int argc, char** argv)
{
    if (argc == 4 && QByteArray(argv[1]) == "--test-session-startup") {
        startupProbeMode = QString::fromLocal8Bit(argv[2]);
        startupProbeRoot = QDir::cleanPath(QString::fromLocal8Bit(argv[3]));
        if (!startupProbeRoot.endsWith("/lasso-test-data", Qt::CaseInsensitive)
            || !QStringList{"normal","invalid","create","write"}.contains(startupProbeMode)) return 3;
        QDir().mkpath(startupProbeRoot);
        QString temp = startupProbeRoot+"/temp";
        if(startupProbeMode=="invalid") { QFile blocked(temp); if(!blocked.open(QIODevice::WriteOnly)) return 3; blocked.write("not a directory"); }
        else if(!QDir().mkpath(temp)) return 3;
        qputenv("TMP",temp.toLocal8Bit()); qputenv("TEMP",temp.toLocal8Bit());
        UBSessionDirectoryTestAccess::fail(startupProbeMode=="create" ? 1 : startupProbeMode=="write" ? 2 : 0);
        qInstallMessageHandler([](QtMsgType, const QMessageLogContext&, const QString& message) {
            fprintf(stderr,"%s\n",message.toUtf8().constData());fflush(stderr);
        });
        char* startupArguments[] = {argv[0], nullptr};
        const int result = pdfboardApplicationMain(1,startupArguments);
        startupProbeReport["exitCode"] = result;
        startupProbeReport["mode"] = startupProbeMode;
        startupProbeReport["observed"] = startupProbeObserved;
        startupProbeReport["sessionPath"] = startupSessionPath;
        startupProbeReport["passed"] = startupProbeObserved && result == (startupProbeMode=="normal" ? 0 : 10)
            && (startupProbeMode=="normal" ? startupProbeReport["reusesSession"].toBool()
                : startupProbeReport["chineseMessage"].toBool() && startupProbeReport["preClassroomEventsSafe"].toBool()
                    && startupProbeReport["fileMessageDelivered"].toBool());
        QFile report(startupProbeRoot+"/startup-results.json");
        if(!report.open(QIODevice::WriteOnly)) return 3;
        report.write(QJsonDocument(startupProbeReport).toJson());
        return result;
    }
    const int result = pdfboardApplicationMain(argc,argv);
    return result != 0 ? result : integrationResult;
}
