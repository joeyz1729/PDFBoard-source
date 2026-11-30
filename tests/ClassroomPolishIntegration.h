// SPDX-License-Identifier: GPL-3.0-only
#include "domain/UBAnnotationColorCommand.h"
#include "gui/UBActionPalette.h"
#include <QColorDialog>
static void runClassroomPolishIntegration(const std::function<void(const char*,bool)>& check,const QString& directory)
{
    auto board=UBApplication::boardController;auto view=board->controlView();auto drawing=UBDrawingController::drawingController();
    auto doc=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(doc);board->zoomRestore();auto page=board->activeScene();
    check("old erase palette slot removed",board->paletteManager()->metaObject()->indexOfMethod("toggleErasePalette(bool)")<0);
    bool paletteExists=false;for(auto widget:QApplication::allWidgets())if(auto p=qobject_cast<UBActionPalette*>(widget))if(p->actions().contains(UBApplication::mainWindow->actionEraseBackground))paletteExists=true;
    check("old erase palette not constructed",!paletteExists);
    check("old erase illustrations absent from binary",!QFile::exists(":/images/erasePalette/eraseAll.svg"));
    drawing->setStylusTool(UBStylusTool::Eraser);QMetaObject::invokeMethod(view,"longPressEvent",Qt::DirectConnection);
    check("eraser hold stays eraser without legacy modal",drawing->stylusTool()==UBStylusTool::Eraser && !QApplication::activeModalWidget());
    QPainterPath circle;circle.addEllipse(QRectF(-70,-70,140,140));auto shape=page->addClassroomPath(circle,QPen(Qt::red,5),true);
    drawing->setStylusTool(UBStylusTool::Selector);shape->setSelected(true);QApplication::processEvents();
    auto ratio=UBApplication::mainWindow->findChild<QAction*>("shapeKeepAspect");
    check("circle selection defaults to visible ratio lock",ratio && ratio->isVisible() && ratio->isChecked());
    auto drag=[&](QPointF start,QPointF end){for(auto type:{QEvent::MouseButtonPress,QEvent::MouseMove,QEvent::MouseButtonRelease}){auto p=view->mapFromScene(type==QEvent::MouseButtonPress?start:end);QMouseEvent e(type,p,view->viewport()->mapToGlobal(p),type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(view->viewport(),&e);}};
    drag({70,0},{110,0});QPainterPath path;QPen pen;auto selected=page->selectedItems();
    bool read=selected.size()==1 && UBEditableShape::read(selected.first(),path,pen);
    check("circle control drag scales both axes around center",read && path.boundingRect().width()>210 && qAbs(path.boundingRect().width()-path.boundingRect().height())<.1 && QLineF(path.boundingRect().center(),QPointF()).length()<1);
    ratio->trigger();drag({110,0},{140,0});selected=page->selectedItems();read=selected.size()==1 && UBEditableShape::read(selected.first(),path,pen);
    check("unlock permits circle to become ellipse",read && path.boundingRect().width()>path.boundingRect().height()+40);
    UBApplication::undoStack->undo();UBApplication::undoStack->undo();page->deselectAllItems();
    QPainterPath line;line.moveTo(-100,0);line.lineTo(100,0);auto marker=page->addClassroomPath(line,QPen(QColor(255,200,0,89),12));
    QPixmap image(220,100);image.fill(Qt::white);auto pic=page->addPixmap(image,nullptr,QPointF(),1,false);pic->setSelected(true);page->setSelectedZLevel(pic);
    check("new selected image remains below older annotations",pic->zValue()<shape->zValue() && pic->zValue()<marker->zValue());
    pic->setSelected(true);shape->setSelected(true);marker->setSelected(true);
    auto blue=UBApplication::mainWindow->findChild<QAction*>("selectionColor_1565c0");
    check("selection uses same six color swatches as pen",blue && blue->icon().cacheKey()==UBApplication::mainWindow->findChild<QAction*>("inkColor_1565c0")->icon().cacheKey());
    auto window=UBApplication::mainWindow;window->activateWindow();window->raise();QApplication::processEvents();
    const int colorUndo=UBApplication::undoStack->index();const auto beforeColorTransform=view->viewportTransform();
    auto device=new QPointingDevice("Selection color touch",981628,QInputDevice::DeviceType::TouchScreen,QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position|QInputDevice::Capability::Area,10,0,QString(),QPointingDeviceUniqueId(),qApp);
    QWindowSystemInterface::registerInputDevice(device);
    auto bar=window->findChild<QToolBar*>("pdfBoardToolOptions");auto button=bar->widgetForAction(blue);auto handle=window->windowHandle();
    QWindowSystemInterface::TouchPoint point;point.id=0;const auto global=button->mapToGlobal(button->rect().center());point.area=QHighDpi::toNativePixels(QRectF(QPointF(global)-QPointF(3,3),QSizeF(6,6)),handle);point.pressure=1;point.state=QEventPoint::State::Pressed;
    QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(handle,device,{point});QApplication::processEvents();
    point.state=QEventPoint::State::Released;point.pressure=0;QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(handle,device,{point});QApplication::processEvents();
    check("touch color swatch changes only one undo step and never zooms",UBApplication::undoStack->index()==colorUndo+1 && view->viewportTransform()==beforeColorTransform);
    check("swatch recolors without opening dialog",!QApplication::activeModalWidget());
    bool colors=true,alpha=false;for(auto item:page->items())if(auto ink=dynamic_cast<UBGraphicsPolygonItem*>(item)){colors &= ink->color().red()==21 && ink->colorOnLightBackground().blue()==192;if(ink->color().alpha()==89)alpha=true;}
    check("multiselection recolors ink and retains marker alpha",colors && alpha);
    check("recolor updates editable shape metadata",UBEditableShape::read(shape,path,pen) && pen.color()==QColor("#1565c0"));
    check("recolor leaves selected image pixels untouched",pic->pixmap().toImage().pixelColor(30,30)==Qt::white);
    UBApplication::undoStack->undo();check("recolor undo restores shape metadata",UBEditableShape::read(shape,path,pen) && pen.color()==Qt::red);UBApplication::undoStack->redo();
    board->persistCurrentScene(true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();UBExportFullPDF exporter;
    check("recolored image and ink document exports",exporter.persistsDocument(doc,directory+"/recolored-annotations.pdf"));
    auto loaded=UBSvgSubsetAdaptor::loadScene(doc,0);qreal imageZ=-1e20,inkZ=1e20;bool persistedBlue=false;
    for(auto item:loaded->items()){
        if(item->type()==UBGraphicsPixmapItem::Type)imageZ=qMax(imageZ,item->zValue());
        if(item->type()==UBGraphicsStrokesGroup::Type)inkZ=qMin(inkZ,item->zValue());
        if(auto ink=dynamic_cast<UBGraphicsPolygonItem*>(item))persistedBlue |= ink->colorOnLightBackground().blue()==192 && ink->colorOnLightBackground().red()==21;
    }
    check("image layer and annotation color survive page reload",imageZ<inkZ && persistedBlue);
    XPDFRenderer renderer(directory+"/recolored-annotations.pdf",false);const auto size=renderer.pageSizeF(1);
    QImage exported(1684,1190,QImage::Format_ARGB32_Premultiplied);exported.fill(Qt::white);QPainter painter(&exported);painter.scale(exported.width()/size.width(),exported.height()/size.height());renderer.render(&painter,1,false);painter.end();
    const auto paper=page->classroomPageRect();const QPoint testPoint(qRound((70-paper.left())/paper.width()*exported.width()),qRound((0-paper.top())/paper.height()*exported.height()));
    const auto pixel=exported.pixelColor(testPoint);check("exported PDF keeps recolored ink above white image",renderer.isValid() && pixel.blue()>pixel.red()+40);exported.save(directory+"/recolored-pdf.png");
    page->deselectAllItems();shape->setSelected(true);QApplication::processEvents();UBApplication::mainWindow->grab().save(directory+"/classroom-polish.png");
}
