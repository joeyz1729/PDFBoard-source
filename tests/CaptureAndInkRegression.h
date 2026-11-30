#include "domain/UBGraphicsPixmapItem.h"
// SPDX-License-Identifier: GPL-3.0-only
#include <QPdfWriter>
#include <QPageSize>
#include <QClipboard>
static void runCaptureAndInkRegression(const std::function<void(const char*,bool)>& check,const QString& directory)
{
    auto board=UBApplication::boardController;auto view=board->controlView();auto drawing=UBDrawingController::drawingController();
    auto ui=dynamic_cast<UBPDFBoardInterface*>(UBApplication::mainWindow->findChild<QObject*>("pdfBoardInterface"));
    auto doc=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(doc);board->zoomRestore();auto scene=board->activeScene();
    const QList<QPointF> points={{-220,50},{160,-80},{190,-70},{-170,35},{80,140},{-160,-130},{130,100},{180,90}};
    QList<QPair<QPointF,qreal>> samples;for(auto p:points)samples.append(qMakePair(p,.9));QPen pen(QColor("#168039"),13,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin);
    auto preview=UBInkMaterial::fountain(samples,pen,false),finished=UBInkMaterial::fountain(samples,pen,true);
    auto covered=[&](const QPainterPath& path){for(int i=1;i<points.size();++i)for(int k=1;k<20;++k)if(!path.contains(points[i-1]+(points[i]-points[i-1])*(k/20.)))return false;return true;};
    check("crossing and retraced fountain preview covers every centerline",covered(preview));check("finished fountain has no cancellation holes",covered(finished));
    auto group=scene->addClassroomPath(finished,pen,false,true);
    auto geometry=[](QGraphicsItem* item){QPainterPath result;result.setFillRule(Qt::WindingFill);for(auto child:item->childItems())result=result.united(child->mapToScene(child->shape()));return result;};
    check("committed fountain contours preserve solid overlaps",group && covered(geometry(group)));
    board->persistCurrentScene(true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();auto loaded=UBSvgSubsetAdaptor::loadScene(doc,0);
    bool solid=false;for(auto item:loaded->items())if(item->type()==UBGraphicsStrokesGroup::Type)solid|=covered(geometry(item));check("crossing ink remains filled after SVG round trip",solid);
    QImage ink(900,600,QImage::Format_ARGB32_Premultiplied);ink.fill(Qt::white);QPainter ip(&ink);ip.setRenderHint(QPainter::Antialiasing);scene->render(&ip,QRectF(0,0,900,600),QRectF(-300,-200,600,400));ip.end();ink.save(directory+"/ink-crossing-regression.png");
    UBExportFullPDF inkExporter;const auto inkPdf=directory+"/ink-overlap.pdf";
    check("crossing ink exports to PDF",inkExporter.persistsDocument(doc,inkPdf));
    XPDFRenderer renderer(inkPdf,false);const auto natural=renderer.pageSizeF(1);
    QImage pdfInk(1684,1190,QImage::Format_ARGB32_Premultiplied);pdfInk.fill(Qt::white);
    QPainter pdfPainter(&pdfInk);pdfPainter.scale(pdfInk.width()/natural.width(),pdfInk.height()/natural.height());renderer.render(&pdfPainter,1,false);pdfPainter.end();
    bool pdfSolid=renderer.isValid();const auto paper=scene->classroomPageRect();
    for(int i=1;i<points.size();++i)for(int k=2;k<18;++k){const auto p=points[i-1]+(points[i]-points[i-1])*(k/20.);const QPoint pixel(qRound((p.x()-paper.left())/paper.width()*pdfInk.width()),qRound((p.y()-paper.top())/paper.height()*pdfInk.height()));const auto c=pdfInk.pixelColor(pixel);pdfSolid&=c.green()>c.red()+30;}
    check("PDF rendering preserves solid crossing centerlines",pdfSolid);pdfInk.save(directory+"/ink-overlap-export.png");
    // A real vector PDF with no annotation items, not a screenshot background.
    const QString pdf=directory+"/capture-source-"+QUuid::createUuid().toString(QUuid::WithoutBraces)+".pdf";
    {QPdfWriter writer(pdf);writer.setResolution(72);writer.setPageSize(QPageSize(QPageSize::A4));writer.setPageMargins(QMarginsF());QPainter p(&writer);p.setPen(Qt::black);p.setFont(QFont("Arial",22));p.drawText(QRectF(80,180,400,180),Qt::AlignCenter,QStringLiteral("Problem 1\nFind x if x + 2 = 5."));p.end();}
    auto imported=UBDocumentManager::documentManager()->importFile(QFile(pdf),"");check("unannotated vector PDF imports for capture",bool(imported));if(!imported)return;
    board->setActiveDocumentScene(imported,0,true,true);board->zoomRestore();scene=board->activeScene();
    auto capture=UBApplication::mainWindow->findChild<QAction*>("capturePageRegion");check("capture is in file menu and removed from lasso",capture && !UBApplication::mainWindow->findChild<QAction*>("captureLasso"));
    auto mouse=[&](QEvent::Type type,QPointF p){const QPointF local=view->mapFromScene(p);QMouseEvent event(type,local,view->viewport()->mapToGlobal(local.toPoint()),type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(view->viewport(),&event);};
    auto choose=[&](int destination,bool annotations){QTimer::singleShot(150,[&,destination,annotations]{auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());check("rectangle release opens screenshot actions",dialog && dialog->objectName()=="pageCaptureDialog");if(!dialog)return;check("capture dialog fits small classroom window",dialog->width()<=640 && dialog->height()<=440);check("capture has no annotations toggle or clipboard destination", !dialog->findChild<QCheckBox*>("captureAnnotations") && !dialog->findChild<QPushButton*>("captureDestination0"));dialog->grab().save(directory+"/rectangle-capture.png");if(destination==2)QTimer::singleShot(120,[]{auto insert=qobject_cast<QDialog*>(QApplication::activeModalWidget());if(insert)insert->accept();});dialog->findChild<QPushButton*>(QString("captureDestination%1").arg(destination))->click();});};
    auto rectangle=[&]{mouse(QEvent::MouseButtonPress,{-240,-260});mouse(QEvent::MouseMove,{240,0});mouse(QEvent::MouseButtonRelease,{240,0});QApplication::processEvents();};
    QApplication::clipboard()->setText("capture clipboard sentinel");
    UBApplication::mainWindow->resize(640,480);QApplication::processEvents();board->zoomRestore();
    drawing->setStylusTool(UBStylusTool::Pen);capture->trigger();choose(1,true);rectangle();
    check("capture insertion leaves clipboard unchanged",QApplication::clipboard()->text()=="capture clipboard sentinel");
    scene->setRenderingQuality(UBItem::RenderingQualityNormal,UBItem::CacheNotAllowed);
    const auto captureContext=scene->renderingContext();
    auto image=ui->captureLasso(true);int dark=0;for(int y=0;y<image.height();y+=3)for(int x=0;x<image.width();x+=3)if(qGray(image.pixel(x,y))<100)++dark;
    bool renderingRestored=scene->renderingContext()==captureContext;
    for(auto item:scene->items())if(auto model=dynamic_cast<UBItem*>(item))
        renderingRestored &= model->renderingQuality()==UBItem::RenderingQualityNormal && model->cacheBehavior()==UBItem::CacheNotAllowed;
    check("capture restores previous per-item render quality and cache policy",renderingRestored);
    scene->setRenderingQuality(UBItem::RenderingQualityHigh,UBItem::CacheAllowed);
    check("plain PDF rectangular capture has high resolution printed content",image.width()>1500 && dark>100);
    check("capture returns to previous tool with one image undo",drawing->stylusTool()==UBStylusTool::Pen && UBApplication::undoStack->index()==1);
    UBApplication::undoStack->undo();
    const auto bounds=view->classroomCaptureRect();QPainterPath mark;mark.moveTo(-100,-100);mark.lineTo(100,-100);scene->addClassroomPath(mark,QPen(Qt::red,10));
    check("capture rectangle stays independent of annotation bounds",view->classroomCaptureRect()==bounds && ui->captureLasso(true)!=ui->captureLasso(false));
    capture->trigger();choose(2,true);rectangle();check("capture creates next blank page and pastes question",imported->pageCount()==2 && board->activeSceneIndex()==1 && !board->activeScene()->isEmpty());
    for(auto item:board->activeScene()->items())if(item->type()==UBGraphicsPixmapItem::Type)check("captured question starts at new page top margin",qAbs(item->sceneBoundingRect().top()-board->activeScene()->classroomPageRect().top()-24)<1 && qAbs(item->sceneBoundingRect().center().x())<1);
    check("capture leaves original PDF annotations intact",scene->items().contains(scene->backgroundObject()) && !scene->isEmpty());
    UBApplication::undoStack->undo();check("pasted question can be undone",board->activeScene()->isEmpty());UBApplication::undoStack->redo();
    auto newPage=board->activeScene();
    const int pagesBeforeCancel=imported->pageCount(), undoBeforeCancel=UBApplication::undoStack->index();
    capture->trigger();
    QTimer::singleShot(150,[&]{if(auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()))dialog->reject();});
    rectangle();
    check("cancel capture does not insert or add a page", imported->pageCount()==pagesBeforeCancel && UBApplication::undoStack->index()==undoBeforeCancel);
    capture->trigger();
    QTimer::singleShot(150,[&]{if(auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget())) {
        QTimer::singleShot(120,[]{if(auto insert=qobject_cast<QDialog*>(QApplication::activeModalWidget()))insert->reject();});
        dialog->findChild<QPushButton*>("captureDestination2")->click();
    }});
    rectangle();
    check("cancel insert page does not paste or change page count", imported->pageCount()==pagesBeforeCancel && UBApplication::undoStack->index()==undoBeforeCancel);
    check("new page capture leaves clipboard unchanged",QApplication::clipboard()->text()=="capture clipboard sentinel");
    capture->trigger();mouse(QEvent::MouseButtonPress,{-100,-100});mouse(QEvent::MouseMove,{50,0});
    QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);QApplication::sendEvent(view,&escape);QApplication::processEvents();check("Escape cancels rectangle without drawing or popup",drawing->stylusTool()==UBStylusTool::Pen && !view->classroomCaptureRect().isValid() && !QApplication::activeModalWidget());
    QPointingDevice finger("Capture finger",792451,QInputDevice::DeviceType::TouchScreen,QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position,10,0);
    auto point=[&](int id,QEventPoint::State state,QPointF p){const QPointF local=view->mapFromScene(p);QEventPoint pnt(id,state,local,view->viewport()->mapToGlobal(local.toPoint()));QMutableEventPoint::setEllipseDiameters(pnt,QSizeF(40,40));return pnt;};
    auto touch=[&](QEvent::Type t,const QList<QEventPoint>& pts){QTouchEvent event(t,&finger,Qt::NoModifier,pts);QApplication::sendEvent(view->viewport(),&event);};
    using S=QEventPoint::State;capture->trigger();choose(1,true);touch(QEvent::TouchBegin,{point(1,S::Pressed,{-200,-150})});check("large contact in capture mode cannot erase annotations",drawing->stylusTool()==UBStylusTool::Capture);touch(QEvent::TouchUpdate,{point(1,S::Updated,{200,100})});touch(QEvent::TouchEnd,{point(1,S::Released,{200,100})});QApplication::processEvents();
    check("single finger rectangle captures with no ink gesture",drawing->stylusTool()==UBStylusTool::Pen && !view->classroomGestureActive() && !ui->captureLasso(true).isNull());
    capture->trigger();auto cancel=UBApplication::mainWindow->findChild<QAction*>("cancelRectangleCapture");check("touchscreen has a visible capture cancel action",cancel && cancel->isVisible());if(cancel)cancel->trigger();check("cancel button returns to previous tool",drawing->stylusTool()==UBStylusTool::Pen);
    capture->trigger();touch(QEvent::TouchBegin,{point(1,S::Pressed,{-100,-100})});touch(QEvent::TouchUpdate,{point(1,S::Updated,{50,0})});touch(QEvent::TouchUpdate,{point(1,S::Stationary,{50,0}),point(2,S::Pressed,{100,0})});touch(QEvent::TouchCancel,{});check("second finger cancels provisional capture rectangle",!view->classroomCaptureRect().isValid() && !QApplication::activeModalWidget());drawing->setStylusTool(UBStylusTool::Pen);
    board->persistCurrentScene(true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();UBExportFullPDF exporter;check("new page with captured question exports to PDF",exporter.persistsDocument(imported,directory+"/captured-question.pdf"));
}
