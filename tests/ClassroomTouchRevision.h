// SPDX-License-Identifier: GPL-3.0-only
#include <private/qeventpoint_p.h>
static void runClassroomTouchRevision(const std::function<void(const char*,bool)>& check)
{
    auto board=UBApplication::boardController;auto view=board->controlView();auto drawing=UBDrawingController::drawingController();
    auto doc=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(doc);
    board->insertBlankPage(false,QSize(595,842),UBPageBackground::plain,QSizeF(595.276,841.89));board->zoomRestore();
    auto scene=board->activeScene();
    auto fit=UBApplication::mainWindow->findChild<QAction*>("fitPage");auto width=UBApplication::mainWindow->findChild<QAction*>("fitWidth");
    check("separate page and width fit actions exist",fit && width);
    width->trigger();
    const qreal paperWidth=view->viewportTransform().mapRect(scene->classroomPageRect()).width();
    check("portrait page fits available width",qAbs(paperWidth-(view->viewport()->width()-48))<4);
    fit->trigger();check("page fit remains available",qAbs(board->currentZoom()-1)<.001);
    board->zoom(4,QPointF());
    QPointingDevice device("Large contact test",123459,QInputDevice::DeviceType::TouchScreen,QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position|QInputDevice::Capability::Area,10,0);
    using State=QEventPoint::State;
    auto point=[&](int id,State state,QPointF pixel,QSizeF size=QSizeF(15,15)) {QEventPoint p(id,state,pixel,QPointF(view->viewport()->mapToGlobal(pixel.toPoint())));QMutableEventPoint::setEllipseDiameters(p,size);return p;};
    auto touch=[&](QEvent::Type type,const QList<QEventPoint>& points){QTouchEvent event(type,&device,Qt::NoModifier,points);QApplication::sendEvent(view->viewport(),&event);};
    auto center=QPointF(view->viewport()->rect().center());auto a=center-QPointF(100,0),b=center+QPointF(100,0);
    const auto initial=view->viewportTransform(); const auto scale=view->transform().m11();
    touch(QEvent::TouchBegin,{point(1,State::Pressed,a),point(2,State::Pressed,b)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,a+QPointF(3,2)),point(2,State::Updated,b+QPointF(4,2))});
    check("two finger startup jitter leaves viewport unchanged",view->viewportTransform()==initial);
    touch(QEvent::TouchUpdate,{point(1,State::Updated,a+QPointF(35,30)),point(2,State::Updated,b+QPointF(38,30))});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,a+QPointF(-45,60)),point(2,State::Updated,b+QPointF(130,60))});
    check("pan stays locked despite large distance change",qAbs(view->transform().m11()-scale)<.0001 && view->viewportTransform()!=initial);
    touch(QEvent::TouchCancel,{});
    touch(QEvent::TouchBegin,{point(1,State::Pressed,a),point(2,State::Pressed,b)});
    auto anchor=view->viewportTransform().inverted().map(center);
    touch(QEvent::TouchUpdate,{point(1,State::Updated,a-QPointF(25,0)),point(2,State::Updated,b+QPointF(25,0))});
    const auto zoomed=view->viewportTransform();
    touch(QEvent::TouchUpdate,{point(1,State::Updated,a+QPointF(35,40)),point(2,State::Updated,b+QPointF(85,40))});
    check("zoom stays locked and ignores subsequent pan",view->viewportTransform()==zoomed && QLineF(view->viewportTransform().map(anchor),center).length()<2);
    touch(QEvent::TouchEnd,{point(1,State::Released,a),point(2,State::Released,b)});
    // Fresh scene for erase rollback and temporary tool restoration.
    doc=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(doc);board->zoomRestore();scene=board->activeScene();
    QPainterPath ink;ink.moveTo(-120,0);ink.lineTo(120,0);scene->addClassroomPath(ink,QPen(Qt::black,6));
    auto render=[&]{QImage image(640,480,QImage::Format_RGB32);image.fill(Qt::white);QPainter painter(&image);scene->render(&painter,QRectF(0,0,640,480),scene->classroomPageRect());return image;};
    auto at=[&](QPointF p){return QPointF(view->mapFromScene(p));};
    const auto original=render();drawing->setEraserWidthIndex(0);drawing->setStylusTool(UBStylusTool::Pen);view->configurePalmEraser(true,20);
    auto start=at(QPointF(0,0)),end=at(QPointF(25,0));const int undo=UBApplication::undoStack->index();
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start,QSizeF(85,65))});
    check("large contact temporarily selects medium eraser",drawing->stylusTool()==UBStylusTool::Eraser && UBSettings::settings()->eraserWidthIndex()==1);
    touch(QEvent::TouchUpdate,{point(1,State::Updated,end,QSizeF(10,10)),point(2,State::Pressed,at(QPointF(100,80)))});
    check("palm stays eraser when area shrinks or finger joins",drawing->stylusTool()==UBStylusTool::Eraser);
    touch(QEvent::TouchUpdate,{point(1,State::Released,end),point(2,State::Stationary,at(QPointF(100,80)))});
    check("palm lift restores original tool and eraser preset",drawing->stylusTool()==UBStylusTool::Pen && UBSettings::settings()->eraserWidthIndex()==0 && render()!=original && UBApplication::undoStack->index()==undo+1);
    const auto erased=render();touch(QEvent::TouchUpdate,{point(2,State::Updated,at(QPointF(140,100)))});touch(QEvent::TouchEnd,{point(2,State::Released,at(QPointF(140,100)))});
    check("finger remaining after palm cannot draw",render()==erased);
    UBApplication::undoStack->undo();check("one undo restores whole palm erase",render()==original);
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start,QSizeF(85,65))});touch(QEvent::TouchUpdate,{point(1,State::Updated,end,QSizeF(85,65))});touch(QEvent::TouchCancel,{});
    check("palm cancellation restores ink tool and redo",render()==original && drawing->stylusTool()==UBStylusTool::Pen && UBApplication::undoStack->canRedo());
    view->configurePalmEraser(false,20);touch(QEvent::TouchBegin,{point(1,State::Pressed,start,QSizeF(85,65))});
    check("palm eraser can be disabled",drawing->stylusTool()==UBStylusTool::Pen);touch(QEvent::TouchCancel,{});view->configurePalmEraser(true,20);
    check("diagnostics contain measured contact size",view->touchDiagnostic().contains("65"));
    view->configurePalmEraser(true,0);
    check("palm threshold clamps to one",view->touchDiagnostic().contains(QStringLiteral("阈值 1 像素")));
    view->configurePalmEraser(true,120);
    check("palm threshold clamps to one hundred",view->touchDiagnostic().contains(QStringLiteral("阈值 100 像素")));
    view->configurePalmEraser(true,20);drawing->setStylusTool(UBStylusTool::Pen);
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start),point(2,State::Pressed,end),point(3,State::Pressed,end+QPointF(50,0))});
    check("three small contacts never activate quick eraser",drawing->stylusTool()==UBStylusTool::Pen && render()==original);
    touch(QEvent::TouchCancel,{});

    auto minimize=UBApplication::mainWindow->findChild<QAction*>("minimizePDFBoard");const auto windowState=UBApplication::mainWindow->windowState();
    minimize->trigger();QApplication::processEvents();check("menu minimizes window without closing document",UBApplication::mainWindow->isMinimized() && board->activeScene()==scene);
    UBApplication::mainWindow->setWindowState(windowState);UBApplication::mainWindow->show();QApplication::processEvents();
}
