// SPDX-License-Identifier: GPL-3.0-only
#include "domain/UBEditableShape.h"
static void runShapeEditIntegration(const std::function<void(const char*,bool)>& check) {
    QPainterPath line;line.moveTo(-100,0);line.lineTo(100,0);
    QPainterPath arc;arc.moveTo(-100,0);arc.quadTo(0,-120,100,0);
    QPainterPath rect;rect.addRect(-100,-60,200,120);
    QPainterPath oval;oval.addEllipse(QRectF(-90,-60,180,120));
    auto end=UBEditableShape::dragged(line,1,QPointF(140,45),1);
    check("shape endpoint keeps opposite endpoint",end.pointAtPercent(0)==line.pointAtPercent(0) && end.pointAtPercent(1)==QPointF(140,45));
    auto bend=UBEditableShape::dragged(arc,2,QPointF(20,-90),1);
    check("arc middle handle is on actual curve",QLineF(bend.pointAtPercent(.5),QPointF(20,-90)).length()<.001);
    auto edge=UBEditableShape::dragged(rect,5,QPointF(150,0),1);
    check("rectangle edge drag leaves opposite edge fixed",edge.boundingRect().left()==-100 && edge.boundingRect().right()==150 && edge.boundingRect().height()==120);
    auto stretched=UBEditableShape::dragged(oval,0,QPointF(150,0),1);
    check("ellipse axis drag preserves center and other axis",stretched.boundingRect().center()==QPointF() && qAbs(stretched.boundingRect().width()-300)<.001 && qAbs(stretched.boundingRect().height()-120)<.001);
    auto rotated=UBEditableShape::dragged(oval,4,QPointF(2,120),1);
    check("ellipse rotation snaps to cardinal axis",qAbs(rotated.boundingRect().width()-120)<.01 && qAbs(rotated.boundingRect().height()-180)<.01);
    auto board=UBApplication::boardController;auto view=board->controlView();auto drawing=UBDrawingController::drawingController();
    auto mouse=[&](QEvent::Type type,QPointF p){QPointF pixel=view->mapFromScene(p);QMouseEvent event(type,pixel,QPointF(view->viewport()->mapToGlobal(pixel.toPoint())),type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(view->viewport(),&event);};
    int type=0;
    for(const auto& original:{line,arc,rect,oval}) {
        auto doc=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(doc);board->zoomRestore();auto scene=board->activeScene();
        auto item=scene->addClassroomPath(original,QPen(Qt::blue,4,Qt::DashLine),true);drawing->setStylusTool(UBStylusTool::Selector);item->setSelected(true);scene->updateSelectionFrame();
        QPainterPath read;QPen pen;check("new shape retains editable geometry",UBEditableShape::read(item,read,pen));
        const int handle=type==0?1:type==1?2:type==2?5:0;
        const auto handles=UBEditableShape::handles(original,view->transform().m11());const auto target=handles[handle]+QPointF(40,20);
        const int undo=UBApplication::undoStack->index();
        mouse(QEvent::MouseButtonPress,handles[handle]);mouse(QEvent::MouseMove,target);mouse(QEvent::MouseButtonRelease,target);
        const auto selected=scene->selectedItems();auto edited=selected.size()==1?selected.first():nullptr;
        check("control point drag replaces shape in one undo",edited && edited!=item && UBApplication::undoStack->index()==undo+1 && UBEditableShape::read(edited,read,pen));
        if(edited) {
            check("edited shape retains dash and color",pen.style()==Qt::DashLine && pen.color()==Qt::blue);
            UBApplication::undoStack->undo();check("shape edit undo restores original object",item->scene()==scene.get() && edited->scene()==nullptr);
            UBApplication::undoStack->redo();check("shape edit redo restores edited object",edited->scene()==scene.get() && item->scene()==nullptr);
            scene->deselectAllItems();edited->setSelected(true);
            auto clone=dynamic_cast<QGraphicsItem*>(dynamic_cast<UBItem*>(edited)->deepCopy());QPainterPath cloned;QPen clonePen;
            check("copied shape retains control geometry",clone && UBEditableShape::read(clone,cloned,clonePen));delete clone;
            board->persistCurrentScene(false,true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();auto loaded=UBSvgSubsetAdaptor::loadScene(doc,0);bool recovered=false;
            if(loaded)for(auto object:loaded->items()) if(object->type()==UBGraphicsStrokesGroup::Type) recovered|=UBEditableShape::read(object,cloned,clonePen);
            check("saved shape reloads with editable controls",recovered);
            auto before=edited;const auto h=UBEditableShape::handles(read,view->transform().m11());
            mouse(QEvent::MouseButtonPress,h[0]);mouse(QEvent::MouseMove,h[0]+QPointF(20,30));QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);QApplication::sendEvent(view,&escape);
            check("escape cancels control edit without undo step",before->scene()==scene.get() && before->opacity()==1 && UBApplication::undoStack->index()==undo+1);
            scene->deselectAllItems();before->setSelected(true);scene->updateSelectionFrame();QApplication::processEvents();
            UBApplication::mainWindow->grab().save(UBSettings::userDataDirectory()+QString("/shape-controls-%1.png").arg(type));
            if(type==3) {
                QPointingDevice device("Shape handles touchscreen",9234,QInputDevice::DeviceType::TouchScreen,QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position,10,0);
                auto touchPoint=[&](int id,QEventPoint::State state,QPointF position){QPointF pixel=view->mapFromScene(position);return QEventPoint(id,state,pixel,QPointF(view->viewport()->mapToGlobal(pixel.toPoint())));};
                auto touch=[&](QEvent::Type kind,const QList<QEventPoint>& points){QTouchEvent event(kind,&device,Qt::NoModifier,points);QApplication::sendEvent(view->viewport(),&event);};
                const int history=UBApplication::undoStack->index();
                touch(QEvent::TouchBegin,{touchPoint(1,QEventPoint::State::Pressed,h[0])});
                touch(QEvent::TouchUpdate,{touchPoint(1,QEventPoint::State::Updated,h[0]+QPointF(15,0))});
                touch(QEvent::TouchUpdate,{touchPoint(1,QEventPoint::State::Stationary,h[0]+QPointF(15,0)),touchPoint(2,QEventPoint::State::Pressed,h[0]+QPointF(60,60))});
                touch(QEvent::TouchCancel,{});
                check("second finger cancels shape handle preview without committing",before->opacity()==1 && UBApplication::undoStack->index()==history && before->scene()==scene.get());
                touch(QEvent::TouchBegin,{touchPoint(1,QEventPoint::State::Pressed,h[0])});
                touch(QEvent::TouchUpdate,{touchPoint(1,QEventPoint::State::Updated,h[0]+QPointF(20,0))});
                touch(QEvent::TouchEnd,{touchPoint(1,QEventPoint::State::Released,h[0]+QPointF(20,0))});
                check("single finger edits shape handle in one undo",UBApplication::undoStack->index()==history+1 && before->scene()==nullptr);
            }
            UBExportFullPDF exporter;check("edited shape exports",exporter.persistsDocument(doc,UBSettings::userDataDirectory()+QString("/shape-controls-%1.pdf").arg(type)));
            if(type==0){
                drawing->setStylusTool(UBStylusTool::Eraser);scene->inputDevicePress(QPointF(0,10),1,Qt::NoModifier);scene->inputDeviceMove(QPointF(0,30),1,Qt::NoModifier);scene->inputDeviceRelease(UBStylusTool::Eraser,Qt::NoModifier);
                check("partial erasure disables stale shape controls",!UBEditableShape::read(before,cloned,clonePen));
                UBApplication::undoStack->undo();check("undo erasure restores shape editability",UBEditableShape::read(before,cloned,clonePen));
            }
        }
        ++type;
    }
}
