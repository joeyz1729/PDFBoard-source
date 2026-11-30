#include <QTabWidget>
// SPDX-License-Identifier: GPL-3.0-only
#include <QDialogButtonBox>
#include <QScrollArea>
#include <QScroller>
#include <QTabBar>
#include "DialogGeometryIntegration.h"
static void runSettingsIntegration(const std::function<void(const char*,bool)>& check,const QString& directory)
{
    auto action=UBApplication::mainWindow->findChild<QAction*>("classroomSettings");
    check("file menu exposes classroom settings",action!=nullptr);if(!action)return;
    auto menu = UBApplication::mainWindow->findChild<QMenu*>("pdfBoardFileMenu");
    auto toggle = menu ? menu->findChild<QAction*>("palmEraserEnabled") : nullptr;
    check("file menu exposes opt-in palm eraser", toggle && toggle->isCheckable() && !toggle->isChecked());
    if (!toggle) return;
    toggle->trigger();
    QSettings saved(UBSettings::userDataDirectory()+"/PDFBoardInterface.ini",QSettings::IniFormat);
    check("menu opt-in persisted and applied to touch",saved.value("PalmEraserOptIn").toBool()
          && UBApplication::boardController->controlView()->touchDiagnostic().contains(QStringLiteral("大触点橡皮：开启")));
    const QList<QSize> requestedSizes{{560,640},{560,440},{480,360},{400,300}};
    const auto nativeSizes = nativeDialogSizes(UBApplication::mainWindow, requestedSizes, {560,640}, true,
                                              directory+"/settings-native-geometry.json");
    check("settings native geometry evidence recorded",nativeSizes.size()==2*requestedSizes.size());
    if(nativeSizes.size()!=2*requestedSizes.size())return;
    auto open=[&](const std::function<void(QDialog*)>& inspect){
        QTimer::singleShot(120,[&]{auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());check("settings opens a modal dialog",dialog && dialog->objectName()=="classroomSettingsDialog");if(dialog)inspect(dialog);});action->trigger();
    };
    open([&](QDialog* dialog){
        auto tabs=dialog->findChild<QTabWidget*>("settingsTabs");
        auto buttons=dialog->findChild<QDialogButtonBox*>();
        check("settings window including frame fits current screen",dialog->screen()->availableGeometry().contains(dialog->frameGeometry()));
        const int undoBefore=UBApplication::undoStack->index();
        for(int sizeIndex=0;sizeIndex<requestedSizes.size();++sizeIndex) {
            const auto size=requestedSizes[sizeIndex];
            dialog->setFixedSize(size);settleDialogGeometry();
            check(QString("settings requested %1x%2 actual %3x%4 native first sample %5x%6 matches bounded native outcomes").arg(size.width()).arg(size.height()).arg(dialog->width()).arg(dialog->height()).arg(nativeSizes[sizeIndex].width()).arg(nativeSizes[sizeIndex].height()).toUtf8().constData(),matchesNativeDialogSizes(dialog->size(),size,nativeSizes,requestedSizes,dialog->devicePixelRatioF()));
            if(size==QSize(400,300))dialog->grab().save(directory+"/settings-400x300.png");
            for(int tab=0;tab<tabs->count();++tab) {
                tabs->setCurrentIndex(tab);QApplication::processEvents();
                auto scroll=qobject_cast<QScrollArea*>(tabs->currentWidget());
                check("each settings tab has a bounded scrolling body",scroll && scroll->horizontalScrollBar()->maximum()==0);
                if(!scroll)continue;
                const auto buttonBounds=QRect(buttons->mapTo(dialog,QPoint()),buttons->size());
                scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());QApplication::processEvents();
                bool visible=dialog->rect().contains(buttonBounds) && buttonBounds==QRect(buttons->mapTo(dialog,QPoint()),buttons->size());
                for(auto button:buttons->buttons())visible &= buttons->rect().contains(button->geometry()) && button->height()>=44;
                check("settings footer actions remain visible and stationary",visible);
                for(auto value:scroll->findChildren<QDoubleSpinBox*>()) {
                    const QPoint center=value->mapTo(scroll->widget(),value->rect().center());
                    scroll->ensureVisible(center.x(),center.y(),value->width()/2+1,value->height()/2+1);QApplication::processEvents();
                    check("settings values can be scrolled fully into view",scroll->viewport()->rect().contains(QRect(value->mapTo(scroll->viewport(),QPoint()),value->size())));
                }
                auto bar=tabs->findChild<QTabBar*>();
                check("all settings tabs fit without hidden navigation",bar && bar->rect().contains(bar->tabRect(tab)));
            }
        }
        tabs->setCurrentIndex(0);dialog->setFixedSize(480,360);QApplication::processEvents();
        auto scroll=qobject_cast<QScrollArea*>(tabs->currentWidget());scroll->verticalScrollBar()->setValue(0);
        auto device=new QPointingDevice("Settings scrolling touch",981626,QInputDevice::DeviceType::TouchScreen,QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position|QInputDevice::Capability::Area,10,0,QString(),QPointingDeviceUniqueId(),qApp);
        QWindowSystemInterface::registerInputDevice(device);
        const auto palmBefore=dialog->findChild<QDoubleSpinBox*>("settingPalm")->value();
        const QPoint origin=scroll->viewport()->mapToGlobal(QPoint(5,scroll->viewport()->height()-20));
        for(int i=0;i<=5;++i) {
            QWindowSystemInterface::TouchPoint point;point.id=0;point.pressure=i==5?0:1;
            point.area=QHighDpi::toNativePixels(QRectF(origin-QPoint(0,i*20),QSize(6,6)),dialog->windowHandle());
            point.state=i==0?QEventPoint::State::Pressed:i==5?QEventPoint::State::Released:QEventPoint::State::Updated;
            QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(dialog->windowHandle(),device,{point});
            QEventLoop loop;QTimer::singleShot(40,&loop,&QEventLoop::quit);loop.exec();
        }
        QScroller::scroller(scroll->viewport())->stop();
        check("finger can scroll settings without changing values or canvas",scroll->verticalScrollBar()->value()>0 && dialog->findChild<QDoubleSpinBox*>("settingPalm")->value()==palmBefore && UBApplication::undoStack->index()==undoBefore);
        dialog->grab().save(directory+"/settings-small-scroll.png");
        dialog->setFixedSize(560,640);scroll->verticalScrollBar()->setValue(0);
        check("update settings expose background check and download",dialog->findChild<QCheckBox*>("settingAutoCheck") && dialog->findChild<QCheckBox*>("settingAutoDownload"));
        dialog->findChild<QCheckBox*>("settingAutoCheck")->setChecked(false);dialog->findChild<QCheckBox*>("settingAutoDownload")->setChecked(false);
        auto palm=dialog->findChild<QDoubleSpinBox*>("settingPalm");auto laser=dialog->findChild<QDoubleSpinBox*>("settingLaser");auto hold=dialog->findChild<QDoubleSpinBox*>("settingHold");
        check("settings numeric controls enforce supported ranges",palm->minimum()==1 && palm->maximum()==100 && laser->minimum()==.5 && laser->maximum()==10 && hold->minimum()==.5 && hold->maximum()==3);
        dialog->findChild<QSlider*>("settingPalmSlider")->setValue(73);laser->setValue(.5);hold->setValue(.5);
        check("settings sliders and spin boxes stay synchronized",palm->value()==73 && dialog->findChild<QSlider*>("settingLaserSlider")->value()==5);
        check("settings has only classroom and updates tabs", tabs->count()==2 && !dialog->findChild<QWidget*>("settingsFountainScroll"));
        auto enabled=dialog->findChild<QCheckBox*>("settingPalmEnabled");enabled->setChecked(false);
        check("disabled palm eraser disables threshold controls",!palm->isEnabled() && !dialog->findChild<QSlider*>("settingPalmSlider")->isEnabled());
        dialog->grab().save(directory+"/settings-window.png");dialog->findChild<QTabWidget*>("settingsTabs")->setCurrentIndex(1);QApplication::processEvents();dialog->grab().save(directory+"/update-settings.png");dialog->accept();
    });
    QSettings disk(UBSettings::userDataDirectory()+"/PDFBoardInterface.ini",QSettings::IniFormat);disk.sync();
    check("settings persisted independently of annotations",disk.value("PalmThreshold").toDouble()==73 && disk.value("LaserDurationSeconds").toDouble()==.5 && disk.value("HoldShapeSeconds").toDouble()==.5);
    check("palm disabled choice persists",!disk.value("PalmEraserOptIn").toBool() && !toggle->isChecked());
    check("settings cannot enable fountain", !UBDrawingController::drawingController()->classroomFountain);
    open([&](QDialog* dialog){check("settings reopens with saved values",dialog->findChild<QDoubleSpinBox*>("settingPalm")->value()==73);dialog->findChild<QPushButton*>("restoreSettingsDefaults")->click();check("restore defaults resets all three fields",dialog->findChild<QDoubleSpinBox*>("settingPalm")->value()==20 && dialog->findChild<QDoubleSpinBox*>("settingLaser")->value()==2 && dialog->findChild<QDoubleSpinBox*>("settingHold")->value()==.5);dialog->reject();});
    disk.sync();check("cancel discards default restoration",disk.value("PalmThreshold").toDouble()==73);
    auto board=UBApplication::boardController;auto view=board->controlView();auto drawing=UBDrawingController::drawingController();
    auto doc=UBPersistenceManager::persistenceManager()->createNewDocument();board->setActiveDocumentScene(doc);board->zoomRestore();
    auto mouse=[&](QEvent::Type type,QPointF point){const QPointF local=view->mapFromScene(point);QMouseEvent event(type,local,view->viewport()->mapToGlobal(local.toPoint()),type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);QApplication::sendEvent(view->viewport(),&event);};
    auto wait=[](int ms){QEventLoop loop;QTimer::singleShot(ms,&loop,&QEventLoop::quit);loop.exec();};
    drawing->setStylusTool(UBStylusTool::Pointer);mouse(QEvent::MouseButtonPress,{-100,0});mouse(QEvent::MouseMove,{100,0});mouse(QEvent::MouseButtonRelease,{100,0});
    view->configureClassroomTiming(3000,500);wait(650);check("laser finishes at saved duration and ongoing trail ignores later setting change",view->classroomLaserCount()==0);
    drawing->setStylusTool(UBStylusTool::Pen);drawing->setClassroomInk(false,Qt::black,3,false);
    mouse(QEvent::MouseButtonPress,{-100,0});for(int i=-90;i<=100;i+=10)mouse(QEvent::MouseMove,{qreal(i),0});
    view->configureClassroomTiming(3000,3000);wait(650);check("hold uses configured delay and latches it per stroke",view->classroomHoldRecognized());mouse(QEvent::MouseButtonRelease,{100,0});
    mouse(QEvent::MouseButtonPress,{-100,60});for(int i=-90;i<=100;i+=10)mouse(QEvent::MouseMove,{qreal(i),60});wait(650);check("next stroke uses changed hold delay",!view->classroomHoldRecognized());mouse(QEvent::MouseButtonRelease,{100,60});
    open([&](QDialog* dialog){dialog->findChild<QPushButton*>("restoreSettingsDefaults")->click();dialog->accept();});
    disk.sync();check("restore defaults disables palm eraser",!disk.value("PalmEraserOptIn").toBool() && !toggle->isChecked());
    check("saved defaults keep ordinary pen", !UBDrawingController::drawingController()->classroomFountain);
    disk.sync();check("update defaults persist after restoration",disk.value("Updates/AutoCheck").toBool() && disk.value("Updates/AutoDownload").toBool());
    auto update=UBApplication::mainWindow->findChild<QAction*>("checkPDFBoardUpdates");check("file menu has update action",update!=nullptr);if(update){update->trigger();auto d=UBApplication::mainWindow->findChild<QDialog*>("pdfBoardUpdateDialog");check("update dialog is nonmodal and touch sized",d && !d->isModal() && d->findChild<QPushButton*>("primaryAction")->minimumHeight()>=44);if(d)d->close();}
    disk.sync();check("restored defaults persist after save",disk.value("PalmThreshold").toDouble()==20 && disk.value("LaserDurationSeconds").toDouble()==2 && disk.value("HoldShapeSeconds").toDouble()==.5);
}
