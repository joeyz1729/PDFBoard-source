// SPDX-License-Identifier: GPL-3.0-only
// QPA injection exercises Qt's complete window -> widget -> mouse synthesis path.
// Test-only private API; production uses ordinary QWidget parenting.
#include <qpa/qwindowsysteminterface.h>
#include <private/qhighdpiscaling_p.h>
#include "gui/UBStartupHintsPalette.h"
static void runFloatingTouchIntegration(const std::function<void(const char*,bool)>& check)
{
    auto window=UBApplication::mainWindow;
    auto view=UBApplication::boardController->controlView();
    auto floating=window->findChild<QToolBar*>("pdfBoardToolOptions");
    auto primary=window->findChild<QToolBar*>("pdfBoardToolbar");
    auto drawing=UBDrawingController::drawingController();
    auto settle=[] {QApplication::processEvents();};
    auto pen=qobject_cast<QToolButton*>(primary->widgetForAction(window->actionPen));
    pen->click();settle();if(!floating->isVisible())pen->click();settle();
    window->activateWindow();window->raise();settle();
    auto device=new QPointingDevice("Window routed toolbar touch",981624,QInputDevice::DeviceType::TouchScreen,QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position|QInputDevice::Capability::Area,10,0,QString(),QPointingDeviceUniqueId(),qApp);
    QWindowSystemInterface::registerInputDevice(device);
    auto tap=[&](QWidget* target,QPoint pos) {
        auto handle=target->window()->windowHandle();
        const QPointF global=target->mapToGlobal(pos);
        QWindowSystemInterface::TouchPoint point;
        point.id=0;point.area=QHighDpi::toNativePixels(QRectF(global-QPointF(3,3),QSizeF(6,6)),handle);point.pressure=1;
        point.state=QEventPoint::State::Pressed;
        QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(handle,device,{point});settle();
        point.state=QEventPoint::State::Released;point.pressure=0;
        QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(handle,device,{point});settle();
    };
    const int undo=UBApplication::undoStack->index();const auto transform=view->viewportTransform();
    for(const char* name:{"inkColor_168039","inkColor_1565c0","inkColor_e53935"}) {
        auto action=window->findChild<QAction*>(name);auto button=floating->widgetForAction(action);
        int triggered=0;auto connection=QObject::connect(action,&QAction::triggered,[&]{++triggered;});
        tap(button,button->rect().center());QObject::disconnect(connection);
        check("window routed finger activates floating color exactly once",triggered==1 && action->isChecked());
        check("floating finger tap neither draws nor hides options",floating->isVisible() && UBApplication::undoStack->index()==undo && !view->classroomGestureActive());
    }
    auto preset=window->findChild<QAction*>("inkPreset1");
    auto presetButton=floating->widgetForAction(preset);auto editor=window->findChild<QMenu*>("inkPresetEditor");
    tap(presetButton,presetButton->rect().center());
    if(!editor->isVisible())tap(presetButton,presetButton->rect().center());
    check("window routed touch opens preset editor",editor->isVisible());
    auto width=window->findChild<QDoubleSpinBox*>("inkWidth");const auto oldWidth=width->value();
    if(editor->isVisible())tap(width,QPoint(width->width()-15,10));
    check("touch changes preset width inside popup",width->value()!=oldWidth && UBApplication::undoStack->index()==undo);
    editor->hide();settle();
    auto shape=window->findChild<QComboBox*>("inkShape");tap(shape,shape->rect().center());
    check("touch opens shape drop down",shape->view()->isVisible());
    if(shape->view()->isVisible()) {
        const QRect row=shape->view()->visualRect(shape->model()->index(0,0));
        tap(shape->view()->viewport(),row.center());
    }
    check("touch selects shape without canvas ink",shape->currentIndex()==0 && UBApplication::undoStack->index()==undo && floating->isVisible());
    shape->hidePopup();
    tap(floating,QPoint(4,4));
    check("floating empty border consumes no canvas gesture",floating->isVisible() && UBApplication::undoStack->index()==undo);
    auto eraser=primary->widgetForAction(window->actionEraser);tap(eraser,eraser->rect().center());
    check("window routed touch switches primary tool",drawing->stylusTool()==UBStylusTool::Eraser && floating->isVisible());
    for(auto action:floating->actions())if(action->text()==QStringLiteral("大橡皮")) {
        auto button=floating->widgetForAction(action);tap(button,button->rect().center());
        check("window routed touch changes eraser size",UBSettings::settings()->eraserWidthIndex()==2 && floating->isVisible());
    }
    check("toolbar touch preserves page position and content",view->viewportTransform()==transform && UBApplication::undoStack->index()==undo);
    auto tips=UBApplication::boardController->paletteManager()->tipsPalette();tips->show();settle();
    check("legacy startup guide cannot be shown in classroom mode",!tips->isVisible());
    check("legacy zoom submenu removed",window->findChild<QMenu*>("pdfBoardViewMenu")==nullptr);
    tap(pen,pen->rect().center());settle();
}
