// SPDX-License-Identifier: GPL-3.0-only
// Native Qt touch sequences, delivered to the real board viewport. No hardware claims.
#include <QPointingDevice>
#include <QTouchEvent>
#include <functional>
#include <limits>
#include <QContextMenuEvent>

static void runTouchIntegration(const std::function<void(const char*,bool)>& check)
{
    auto board=UBApplication::boardController;
    auto view=board->controlView();
    auto drawing=UBDrawingController::drawingController();
    auto document=UBPersistenceManager::persistenceManager()->createNewDocument();
    board->setActiveDocumentScene(document);
    board->zoomRestore();
    auto scene=board->activeScene();
    auto style=UBApplication::mainWindow->findChild<QComboBox*>("inkStyle");
    drawing->setStylusTool(UBStylusTool::Pen); style->setCurrentIndex(0);
    QPointingDevice device("Integration touchscreen",123456,QInputDevice::DeviceType::TouchScreen,
        QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position,10,0);
    using State=QEventPoint::State;
    auto point=[&](int id,State state,QPointF pos) { return QEventPoint(id,state,pos,QPointF(view->viewport()->mapToGlobal(pos.toPoint()))); };
    auto touch=[&](QEvent::Type type,const QList<QEventPoint>& points) {
        QTouchEvent event(type,&device,Qt::NoModifier,points);
        QApplication::sendEvent(view->viewport(),&event);
        return event.isAccepted();
    };
    auto pixels=[&](QPointF pos) { return QPointF(view->mapFromScene(pos)); };
    auto groups=[&] { int n=0; for(auto item:scene->items()) if(item->type()==UBGraphicsStrokesGroup::Type) ++n; return n; };
    auto start=pixels(QPointF(-100,0)), end=pixels(QPointF(100,0));
    check("touch viewport accepts native single finger",touch(QEvent::TouchBegin,{point(1,State::Pressed,start)}));
    touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});
    touch(QEvent::TouchEnd,{point(1,State::Released,end)});
    check("single finger commits one editable stroke",groups()==1 && UBApplication::undoStack->count()==1);
    UBApplication::undoStack->undo();
    const int historyCount=UBApplication::undoStack->count();
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});
    touch(QEvent::TouchUpdate,{point(1,State::Stationary,end),point(2,State::Pressed,end+QPointF(100,0))});
    check("second finger cancels provisional solid ink without losing redo",groups()==0 && UBApplication::undoStack->index()==0 && UBApplication::undoStack->count()==historyCount && UBApplication::undoStack->canRedo());
    touch(QEvent::TouchEnd,{point(1,State::Released,end),point(2,State::Released,end+QPointF(100,0))});
    UBApplication::undoStack->redo();
    check("redo survives conversion from writing to navigation",groups()==1);

    // Portrait A4 is narrow: zoom beyond viewport width before testing an unconstrained pinch anchor.
    board->zoom(4.,QPointF());
    QPointF center=view->viewport()->rect().center(), a=center-QPointF(100,0), b=center+QPointF(100,0);
    const auto anchor=view->viewportTransform().inverted().map(center);
    const auto scale=view->transform().m11();
    const int undoIndex=UBApplication::undoStack->index();
    touch(QEvent::TouchBegin,{point(3,State::Pressed,a),point(9,State::Pressed,b)});
    const auto moved=center+QPointF(35,-65);
    a=moved-QPointF(150,0); b=moved+QPointF(150,0);
    touch(QEvent::TouchUpdate,{point(9,State::Updated,b),point(3,State::Updated,a)});
    check("pinch locks zoom around initial finger center",qAbs(view->transform().m11()/scale-1.5)<0.01 && QLineF(view->viewportTransform().map(anchor),center).length()<2.);
    const auto beforeExtra=view->viewportTransform();
    touch(QEvent::TouchUpdate,{point(0,State::Pressed,moved+QPointF(0,100)),point(9,State::Stationary,b),point(3,State::Stationary,a)});
    check("third finger does not replace the active pinch pair",view->viewportTransform()==beforeExtra);
    touch(QEvent::TouchUpdate,{point(0,State::Released,moved+QPointF(0,100)),point(9,State::Released,b),point(3,State::Stationary,a)});
    touch(QEvent::TouchUpdate,{point(3,State::Updated,a+QPointF(80,30))});
    check("remaining finger after pinch never becomes ink",groups()==1 && UBApplication::undoStack->index()==undoIndex && view->viewportTransform()==beforeExtra);
    touch(QEvent::TouchUpdate,{point(3,State::Stationary,a+QPointF(80,30)),point(7,State::Pressed,b)});
    check("replacement second finger rebases without jumping",view->viewportTransform()==beforeExtra);
    touch(QEvent::TouchCancel,{});
    check("touch cancel releases navigation state",!view->classroomGestureActive());
    board->zoomRestore();

    // Cancellation must also restore erasing, lasso movement and custom shapes.
    auto renderInk=[&] {
        QImage image(640,480,QImage::Format_ARGB32); image.fill(Qt::white); QPainter painter(&image);
        scene->render(&painter,QRectF(0,0,640,480),scene->classroomPageRect()); return image;
    };
    const auto beforeErase=renderInk();
    drawing->setStylusTool(UBStylusTool::Eraser);
    start=pixels(QPointF(0,0));
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,start+QPointF(30,0))});
    touch(QEvent::TouchUpdate,{point(1,State::Stationary,start+QPointF(30,0)),point(2,State::Pressed,start+QPointF(100,0))});
    touch(QEvent::TouchEnd,{point(1,State::Released,start+QPointF(30,0)),point(2,State::Released,start+QPointF(100,0))});
    check("second finger restores provisional erasing",renderInk()==beforeErase && UBApplication::undoStack->index()==undoIndex);
    drawing->setStylusTool(UBStylusTool::Pen); style->setCurrentIndex(1);
    start=pixels(QPointF(-100,100)); end=pixels(QPointF(100,100));
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});
    touch(QEvent::TouchUpdate,{point(1,State::Stationary,end),point(2,State::Pressed,end+QPointF(70,0))});
    touch(QEvent::TouchCancel,{});
    check("second finger drops dashed preview without a command",groups()==1 && UBApplication::undoStack->index()==undoIndex);
    style->setCurrentIndex(0);
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});
    QFocusEvent focusOut(QEvent::FocusOut); QApplication::sendEvent(view,&focusOut);
    touch(QEvent::TouchEnd,{point(1,State::Released,end)});
    check("focus loss cancels ink and ignores late release",groups()==1 && !view->classroomGestureActive() && UBApplication::undoStack->index()==undoIndex);
    for (auto type:{QEvent::MouseButtonPress,QEvent::MouseMove,QEvent::MouseButtonRelease}) {
        QMouseEvent duplicate(type,start,start,QPointF(view->viewport()->mapToGlobal(start.toPoint())),type==QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
            type==QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,Qt::NoModifier,Qt::MouseEventSynthesizedBySystem);
        QApplication::sendEvent(view->viewport(),&duplicate);
    }
    check("synthetic mouse duplicate after touch is suppressed",groups()==1 && UBApplication::undoStack->index()==undoIndex);
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});
    touch(QEvent::TouchEnd,{point(1,State::Released,end)});
    check("fresh single touch works after cancellation",groups()==2 && UBApplication::undoStack->index()==undoIndex+1);
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});
    QEvent deactivate(QEvent::WindowDeactivate); QApplication::sendEvent(view,&deactivate);
    touch(QEvent::TouchEnd,{point(1,State::Released,end)});
    check("window deactivation cancels active touch",groups()==2 && !view->classroomGestureActive());

    // Existing selection transforms must roll back as well as ink.
    drawing->setStylusTool(UBStylusTool::Selector);
    QGraphicsItem* selected=nullptr;
    for(auto item:scene->items()) if(item->type()==UBGraphicsStrokesGroup::Type) { selected=item; break; }
    if (selected) {
        selected->setSelected(true); scene->updateSelectionFrame();
        const auto originalTransform=selected->sceneTransform();
        start=pixels(selected->sceneBoundingRect().center()); end=start+QPointF(35,25);
        const int beforeMove=UBApplication::undoStack->index();
        touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
        touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});
        touch(QEvent::TouchUpdate,{point(1,State::Stationary,end),point(2,State::Pressed,end+QPointF(90,0))});
        touch(QEvent::TouchEnd,{point(1,State::Released,end),point(2,State::Released,end+QPointF(90,0))});
        check("second finger restores provisional selection movement",selected->sceneTransform()==originalTransform && UBApplication::undoStack->index()==beforeMove);
        scene->deselectAllItems(); scene->updateSelectionFrame();
    } else check("selection exists for touch cancellation",false);
    auto shape=UBApplication::mainWindow->findChild<QComboBox*>("inkShape");
    shape->setCurrentIndex(2);
    const int beforeShape=groups();
    start=pixels(QPointF(-100,-100)); end=pixels(QPointF(0,-40));
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});
    touch(QEvent::TouchCancel,{});
    check("touch cancel drops shape preview",groups()==beforeShape);
    drawing->setStylusTool(UBStylusTool::Pointer);
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});
    touch(QEvent::TouchUpdate,{point(1,State::Stationary,end),point(2,State::Pressed,end+QPointF(90,0))});
    touch(QEvent::TouchEnd,{point(1,State::Released,end),point(2,State::Released,end+QPointF(90,0))});
    check("navigation cancels provisional laser trail",view->classroomLaserCount()==0);
    drawing->setStylusTool(UBStylusTool::Pen);
    board->zoomRestore();
    center=view->viewport()->rect().center();
    touch(QEvent::TouchBegin,{point(1,State::Pressed,center),point(2,State::Pressed,center+QPointF(1,0))});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,center+QPointF(5,0)),point(2,State::Updated,center+QPointF(5,0))});
    check("coincident contacts cannot produce invalid zoom",qIsFinite(view->transform().m11()) && board->currentZoom()>=1.);
    touch(QEvent::TouchEnd,{});
    // Driver edge cases: final displacement may arrive only with release.
    board->zoomRestore(); drawing->setStylusTool(UBStylusTool::Pen); style->setCurrentIndex(0);
    scene=board->activeScene(); start=pixels(QPointF(-100,-140)); end=pixels(QPointF(180,-140));
    const int beforeEdge=groups(), beforeEdgeUndo=UBApplication::undoStack->index();
    touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,pixels(QPointF(-50,-140)))});
    touch(QEvent::TouchEnd,{point(1,State::Released,end)});
    bool reachesRelease=false; QString releaseBounds;
    for(auto item:scene->items())if(item->type()==UBGraphicsStrokesGroup::Type) {const auto r=item->sceneBoundingRect();releaseBounds+=QString(" [%1,%2,%3,%4]").arg(r.left()).arg(r.top()).arg(r.right()).arg(r.bottom());}
    for(auto item:scene->items())if(item->type()==UBGraphicsStrokesGroup::Type && item->sceneBoundingRect().center().y()<-100 && item->sceneBoundingRect().right()>175) reachesRelease=true;
    check(QString("touch release-only displacement reaches final ink endpoint %1 groups %2/%3").arg(releaseBounds).arg(groups()).arg(beforeEdge).toUtf8().constData(),groups()==beforeEdge+1 && reachesRelease);
    UBApplication::undoStack->undo();
    check("release-only move remains one undo step",groups()==beforeEdge && UBApplication::undoStack->index()==beforeEdgeUndo);
    auto single=[&] {touch(QEvent::TouchBegin,{point(1,State::Pressed,start)});touch(QEvent::TouchUpdate,{point(1,State::Updated,end)});};
    single(); QEvent hide(QEvent::Hide);QApplication::sendEvent(view,&hide);
    touch(QEvent::TouchEnd,{point(1,State::Released,end)});
    check("hidden board cancels touch and ignores late release",groups()==beforeEdge && !view->classroomGestureActive());
    single(); drawing->setStylusTool(UBStylusTool::Eraser);
    touch(QEvent::TouchUpdate,{point(1,State::Updated,start)});touch(QEvent::TouchEnd,{point(1,State::Released,start)});
    check("tool change while finger down cannot commit old ink",groups()==beforeEdge && UBApplication::undoStack->index()==beforeEdgeUndo);
    drawing->setStylusTool(UBStylusTool::Pen);
    single();touch(QEvent::TouchUpdate,{point(7,State::Updated,end)});touch(QEvent::TouchEnd,{point(7,State::Released,end)});
    check("lost primary contact cancels instead of joining another finger",groups()==beforeEdge && !view->classroomGestureActive());
    single();touch(QEvent::TouchCancel,{});single();touch(QEvent::TouchEnd,{point(1,State::Released,end)});
    check("cancelled contact does not block next stroke",groups()==beforeEdge+1);UBApplication::undoStack->undo();
    single();
    QEventPoint invalidPoint(1,State::Updated,QPointF(),QPointF(std::numeric_limits<qreal>::quiet_NaN(),0));
    touch(QEvent::TouchUpdate,{invalidPoint});touch(QEvent::TouchEnd,{});
    check("invalid touch coordinates cancel safely",groups()==beforeEdge && !view->classroomGestureActive() && qIsFinite(view->transform().m11()));
    QContextMenuEvent menu(QContextMenuEvent::Mouse,start.toPoint(),view->viewport()->mapToGlobal(start.toPoint()));
    check("post-touch context menu is consumed",QApplication::sendEvent(view->viewport(),&menu) && menu.isAccepted());
    // Repeat mixed release order/cancellation to catch stuck gesture state.
    bool stable=true;
    for(int i=0;i<30;++i) {
        single();touch(QEvent::TouchUpdate,{point(1,State::Stationary,end),point(8,State::Pressed,end+QPointF(80,0))});
        if(i%2) {touch(QEvent::TouchUpdate,{point(1,State::Released,end),point(8,State::Stationary,end+QPointF(80,0))});touch(QEvent::TouchEnd,{point(8,State::Released,end+QPointF(80,0))});}
        else touch(QEvent::TouchCancel,{});
        stable &= !view->classroomGestureActive() && groups()==beforeEdge && UBApplication::undoStack->index()==beforeEdgeUndo;
    }
    check("30 mixed touch cancel and lift cycles preserve ink and history",stable);
    // A new two-finger gesture can navigate across a real page boundary without ink.
    board->insertBlankPage(false,QSize(1122,794),UBPageBackground::plain,QSizeF(841.89,595.276));
    board->setActiveDocumentScene(0); scene=board->activeScene(); board->zoomRestore();
    const auto target=board->continuousPageRect(1).center();
    const auto delta=(target-view->mapToScene(view->viewport()->rect().center()))*view->transform().m11();
    center=view->viewport()->rect().center(); a=center-QPointF(80,0); b=center+QPointF(80,0);
    const auto originalGlobal=view->viewportTransform().inverted().map(center)+board->continuousPageOffset();
    const int beforeCross=UBApplication::undoStack->index();
    touch(QEvent::TouchBegin,{point(1,State::Pressed,a),point(2,State::Pressed,b)});
    touch(QEvent::TouchUpdate,{point(1,State::Updated,a-delta),point(2,State::Updated,b-delta)});
    touch(QEvent::TouchEnd,{point(1,State::Released,a-delta),point(2,State::Released,b-delta)});
    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    check("two-finger pan navigates continuous page boundary",board->activeSceneIndex()==1 && UBApplication::undoStack->index()==beforeCross);

}
