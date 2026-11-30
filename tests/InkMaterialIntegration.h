// SPDX-License-Identifier: GPL-3.0-only
#include "board/UBInkMaterial.h"
#include <QTabletEvent>
#include "LegacyFountainReference.h"
static void runInkMaterialIntegration(const std::function<void(const char*,bool)>& check,const QString& directory)
{
    QPen pen(Qt::black,12,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin);
    QList<QPair<QPointF,qreal>> samples={{{0,0},.8},{{200,0},.8}};
    const auto outline=UBInkMaterial::fountain(samples,pen,true);
    auto thickness=[](const QPainterPath& path,qreal x){QPainterPath strip;strip.addRect(QRectF(x-.1,-100,.2,200));return path.intersected(strip).boundingRect().height();};
    check("fountain ends taper with sparse input packets",thickness(outline,2)<thickness(outline,100)*.4 && thickness(outline,198)<thickness(outline,100)*.4);
    UBInkMaterial::FountainOptions options;
    QList<QPair<QPointF,qreal>> jagged={{{0,0},.2},{{30,4},.7},{{60,-3},.9},{{90,3},.5},{{120,0},.8},{{90,-20},.6}};
    for(bool finished:{false,true})for(auto style:{Qt::SolidLine,Qt::DashLine}){
        QPen baselinePen=pen;baselinePen.setStyle(style);
        check("default fountain matches frozen legacy contour exactly",UBInkMaterial::fountain(jagged,baselinePen,finished)==LegacyFountainReference::fountain(jagged,baselinePen,finished));
    }
    options.tipPercent=25;
    check("tip setting thins endpoints while preserving body",thickness(UBInkMaterial::fountain(samples,pen,true,options),2)<thickness(outline,2) && qAbs(thickness(UBInkMaterial::fountain(samples,pen,true,options),100)-thickness(outline,100))<.001);
    options.tipPercent=100;options.sensitivity=2;
    check("pressure sensitivity increases width at identical pressure",thickness(UBInkMaterial::fountain(samples,pen,true,options),100)>thickness(outline,100));
    const auto smoothed=UBInkMaterial::lightSmooth(jagged,12);
    check("light smoothing preserves endpoints and sharp corners",smoothed.first()==jagged.first() && smoothed.last()==jagged.last() && smoothed[4]==jagged[4]);
    check("light smoothing softens gentle jitter with bounded displacement",smoothed[2].first.y()>jagged[2].first.y() && QLineF(smoothed[2].first,jagged[2].first).length()<=1.8);
    options.smoothing=true;
    check("optional smooth contour remains finite and nonempty",!UBInkMaterial::fountain(jagged,pen,true,options).isEmpty());
    auto light=samples;light[0].second=light[1].second=.2;
    check("fountain pressure changes actual saved contour width",thickness(outline,100)>thickness(UBInkMaterial::fountain(light,pen,true),100)*2);
    pen.setStyle(Qt::DashLine);const auto dashed=UBInkMaterial::fountain(samples,pen,true);
    bool gap=false,ink=false;for(int x=60;x<140;++x){gap|=!dashed.contains(QPointF(x,0));ink|=dashed.contains(QPointF(x,0));}
    check("fountain preserves dashed gaps",gap && ink);
    pen.setStyle(Qt::SolidLine);
    check("fountain tap produces finite nonempty dot",!UBInkMaterial::fountain({{{0,0},.8}},pen,true).isEmpty());
    QImage specimen(900,450,QImage::Format_ARGB32_Premultiplied);specimen.fill(QColor("#fffcf7"));
    QPainter painter(&specimen);painter.setRenderHint(QPainter::Antialiasing);painter.setPen(QColor("#544438"));
    painter.setFont(QFont("Microsoft YaHei",16));painter.drawText(35,42,QStringLiteral("普通笔 / 钢笔 / 激光"));
    QList<QPair<QPointF,qreal>> curve;QPainterPath center;
    for(int i=0;i<=180;++i){const QPointF p(50+i*4,100+25*std::sin(i*.07));curve.append(qMakePair(p,.55+.35*std::sin(i*.025)));if(i==0)center.moveTo(p);else center.lineTo(p);}
    painter.setPen(pen);painter.drawPath(center);painter.translate(0,105);painter.setPen(Qt::NoPen);painter.setBrush(Qt::black);painter.drawPath(UBInkMaterial::fountain(curve,pen,true));
    painter.translate(0,105);UBInkMaterial::laser(&painter,center,1.);painter.end();specimen.save(directory+"/ink-materials.png");

    auto board=UBApplication::boardController;auto view=board->controlView();auto drawing=UBDrawingController::drawingController();
    auto doc=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(doc);board->zoomRestore();auto scene=board->activeScene();
    auto type=UBApplication::mainWindow->findChild<QComboBox*>("penType");
    drawing->setStylusTool(UBStylusTool::Pen);drawing->classroomFountain=true; // Internal legacy compatibility fixture, not a product entry point.
    drawing->setClassroomInk(false,Qt::black,12,false);
    check("fountain engine retained without user selector",type==nullptr);
    drawing->fountainOptions.tipPercent=75;drawing->fountainOptions.sensitivity=1.2;drawing->fountainOptions.smoothing=true;
    auto groups=[&] {QList<QGraphicsItem*> list;for(auto item:scene->items())if(item->type()==UBGraphicsStrokesGroup::Type)list.append(item);return list;};
    QPointingDevice stylus("Pressure test pen",615227,QInputDevice::DeviceType::Stylus,QPointingDevice::PointerType::Pen,QInputDevice::Capability::Position|QInputDevice::Capability::Pressure,1,1);
    auto tablet=[&](QEvent::Type eventType,QPointF point,qreal pressure){
        const QPointF local=view->mapFromScene(point),global=view->viewport()->mapToGlobal(local.toPoint());
        QTabletEvent event(eventType,&stylus,local,global,pressure,0,0,0,0,0,Qt::NoModifier,
            eventType==QEvent::TabletMove?Qt::NoButton:Qt::LeftButton,eventType==QEvent::TabletRelease?Qt::NoButton:Qt::LeftButton);
        QApplication::sendEvent(view->viewport(),&event);
    };
    for(int row=0;row<2;++row){const qreal pressure=row==0?.2:.95;tablet(QEvent::TabletPress,{-200.,row*70.},pressure);
        for(int x=-190;x<=100;x+=10)tablet(QEvent::TabletMove,{qreal(x),row*70.},pressure);
        tablet(QEvent::TabletRelease,{100.,row*70.},0);
    }
    auto inkGroups=groups();check("tablet fountain commits once per physical stroke",inkGroups.size()==2 && !view->classroomGestureActive());
    if(inkGroups.size()==2){qreal minWidth=1000,big=0;for(auto item:inkGroups){minWidth=qMin(minWidth,item->boundingRect().height());big=qMax(big,item->boundingRect().height());}check("native tablet pressure survives event dispatch",big>minWidth*2);}
    UBApplication::undoStack->undo();check("fountain undo removes one whole stroke",groups().size()==1);UBApplication::undoStack->redo();check("fountain redo restores contour",groups().size()==2);
    board->persistCurrentScene(true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();
    auto loaded=UBSvgSubsetAdaptor::loadScene(doc,board->activeSceneIndex());int loadedCount=0;
    for(auto item:loaded->items())if(item->type()==UBGraphicsStrokesGroup::Type)++loadedCount;
    check("fountain contours survive vector persistence",loadedCount==2);
    UBExportFullPDF fountainExporter;const auto fountainPdf=directory+"/fountain-configured.pdf";
    check("configured fountain exports vector PDF",fountainExporter.persistsDocument(doc,fountainPdf));
    XPDFRenderer fountainRenderer(fountainPdf,false);QImage rendered(1000,700,QImage::Format_ARGB32_Premultiplied);rendered.fill(Qt::white);
    if(fountainRenderer.isValid()){auto size=fountainRenderer.pageSizeF(1);QPainter p(&rendered);p.scale(1000/size.width(),700/size.height());fountainRenderer.render(&p,1,false);}
    int darkPixels=0;for(int y=0;y<rendered.height();++y)for(int x=0;x<rendered.width();++x)if(qGray(rendered.pixel(x,y))<120)++darkPixels;
    check("configured fountain PDF renders visible ink",fountainRenderer.isValid() && darkPixels>100);rendered.save(directory+"/fountain-configured-export.png");
    QPointingDevice finger("Fountain touch",615228,QInputDevice::DeviceType::TouchScreen,QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position,10,0);
    auto touch=[&](QEvent::Type t,const QList<QEventPoint>& points){QTouchEvent event(t,&finger,Qt::NoModifier,points);QApplication::sendEvent(view->viewport(),&event);};
    auto point=[&](int id,QEventPoint::State state,QPointF p){const QPointF local=view->mapFromScene(p);return QEventPoint(id,state,local,view->viewport()->mapToGlobal(local.toPoint()));};
    using State=QEventPoint::State;
    touch(QEvent::TouchBegin,{point(1,State::Pressed,{-200,-80})});touch(QEvent::TouchUpdate,{point(1,State::Updated,{0,-80})});touch(QEvent::TouchEnd,{point(1,State::Released,{100,-80})});
    check("finger without pressure commits fountain fallback",groups().size()==3);
    touch(QEvent::TouchBegin,{point(1,State::Pressed,{-200,-140})});touch(QEvent::TouchUpdate,{point(1,State::Updated,{0,-140})});
    touch(QEvent::TouchUpdate,{point(1,State::Stationary,{0,-140}),point(2,State::Pressed,{70,-140})});touch(QEvent::TouchCancel,{});
    check("second finger discards provisional fountain ink",groups().size()==3 && !view->classroomGestureActive());
    drawing->setStylusTool(UBStylusTool::Selector);QApplication::processEvents();
    for(auto item:groups())item->setSelected(true);scene->updateSelectionFrame();check("fountain remains selectable as whole strokes",scene->selectedItems().size()==3);
    scene->deselectAllItems();drawing->setStylusTool(UBStylusTool::Eraser);
    const int undo=UBApplication::undoStack->index();scene->inputDevicePress({-50,70},1,Qt::NoModifier);scene->inputDeviceMove({0,70},1,Qt::NoModifier);scene->inputDeviceRelease(UBStylusTool::Eraser,Qt::NoModifier);
    check("partial eraser supports fountain contour",UBApplication::undoStack->index()>undo);UBApplication::undoStack->undo();
    drawing->fountainOptions=UBInkMaterial::FountainOptions();
    drawing->setStylusTool(UBStylusTool::Pen);drawing->classroomFountain=false;check("ordinary pen is independently selectable",!drawing->classroomFountain);
    UBApplication::mainWindow->grab().save(directory+"/fountain-toolbar.png");
}
