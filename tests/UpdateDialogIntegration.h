// SPDX-License-Identifier: GPL-3.0-only
#include "update/UpdateDialog.h"
#include "core/UBPDFBoardVersion.h"
#include "DialogGeometryIntegration.h"
struct UpdateDialogTestAccess {
 static void state(UBUpdateController* controller,bool busy,bool ready,int sequence,const QString& notes,const QString& status) {
  controller->mBusy=busy;controller->mResult.ready=ready;
  controller->mResult.manifest.sequence=sequence;controller->mResult.manifest.notes=notes;
  controller->display(status);
 }
};
static void runUpdateDialogIntegration(const std::function<void(const char*,bool)>& check,const QString& directory) {
 auto controller=UBApplication::mainWindow->findChild<UBUpdateController*>("pdfBoardUpdater");
 check("update controller available for offline layout tests",controller!=nullptr);if(!controller)return;
 const QList<QSize> requestedSizes{{640,520},{480,360},{320,300}};
 const auto nativeSizes=nativeDialogSizes(UBApplication::mainWindow,requestedSizes,{640,520},false,directory+"/update-native-geometry.json");
 check("update native geometry evidence recorded",nativeSizes.size()==2*requestedSizes.size());
 if(nativeSizes.size()!=2*requestedSizes.size())return;
 QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
 controller->showDialog();QApplication::processEvents();
 auto dialog=UBApplication::mainWindow->findChild<QDialog*>("pdfBoardUpdateDialog");
 auto content=dialog->findChild<QPlainTextEdit*>("updateContent");
 auto install=dialog->findChild<QPushButton*>("primaryAction");
 auto download=dialog->findChild<QPushButton*>("updateDownload");
 auto pause=dialog->findChild<QPushButton*>("updatePause");
 auto checkButton=dialog->findChild<QPushButton*>("updateCheck");
 QFile changelog(QCoreApplication::applicationDirPath()+"/CHANGELOG.md");changelog.open(QIODevice::ReadOnly);
 const QString notes=QString::fromUtf8(changelog.readAll());
 const QString longPath=QStringLiteral("C:/")+QString(4000,'x');
 for(int sizeIndex=0;sizeIndex<requestedSizes.size();++sizeIndex) {
  const auto size=requestedSizes[sizeIndex];
  UpdateDialogTestAccess::state(controller,false,false,PDFBOARD_UPDATE_SEQUENCE+1,QString(),QStringLiteral("发现新版"));
  dialog->resize(size);settleDialogGeometry();
  const auto emptySize=dialog->size();
  check(QString("update requested %1x%2 actual %3x%4 native first sample %5x%6 matches bounded native outcomes").arg(size.width()).arg(size.height()).arg(emptySize.width()).arg(emptySize.height()).arg(nativeSizes[sizeIndex].width()).arg(nativeSizes[sizeIndex].height()).toUtf8().constData(),matchesNativeDialogSizes(emptySize,size,nativeSizes,requestedSizes,dialog->devicePixelRatioF()));
  for(const QString& sample:QStringList{QString(),notes,notes.repeated(10),longPath}) {
   UpdateDialogTestAccess::state(controller,false,false,PDFBOARD_UPDATE_SEQUENCE+1,sample,QStringLiteral("发现新版"));settleDialogGeometry();
   check("update content never changes settled empty window size",dialog->size()==emptySize);
   check("long update text wraps without horizontal scrolling",content->horizontalScrollBar()->maximum()==0);
   const auto before=install->geometry();
   content->verticalScrollBar()->setValue(content->verticalScrollBar()->maximum());QApplication::processEvents();
   check("update install button stays fixed while reading",install->geometry()==before);
   bool contained=true;
   for(auto button:{checkButton,download,install,pause})if(button->isVisible())contained &= dialog->rect().contains(button->geometry()) && button->height()>=44;
   check("update actions fit inside short narrow window",contained);
  }
 }
 UpdateDialogTestAccess::state(controller,true,false,PDFBOARD_UPDATE_SEQUENCE+1,notes,QStringLiteral("正在下载"));QApplication::processEvents();
 check("busy state exposes pause and disables other actions",pause->isVisible() && !checkButton->isEnabled() && !download->isEnabled() && !install->isEnabled());
 UpdateDialogTestAccess::state(controller,false,false,PDFBOARD_UPDATE_SEQUENCE+1,notes,QStringLiteral("已暂停"));
 check("paused state permits download again",download->isEnabled() && !install->isEnabled() && pause->isHidden());
 UpdateDialogTestAccess::state(controller,false,true,PDFBOARD_UPDATE_SEQUENCE+1,notes,QStringLiteral("更新已准备好"));
 check("ready state enables installation only when available",install->isEnabled() && !download->isEnabled());
 UpdateDialogTestAccess::state(controller,false,false,PDFBOARD_UPDATE_SEQUENCE,notes,longPath);
 check("current version and error state cannot install",!install->isEnabled() && !download->isEnabled() && checkButton->isEnabled());
 dialog->resize(640,520);QApplication::processEvents();
 content->verticalScrollBar()->setValue(0);
 const int undoBefore=UBApplication::undoStack->index();
 auto device=new QPointingDevice("Update content touch",981625,QInputDevice::DeviceType::TouchScreen,QPointingDevice::PointerType::Finger,QInputDevice::Capability::Position|QInputDevice::Capability::Area,10,0,QString(),QPointingDeviceUniqueId(),qApp);
 QWindowSystemInterface::registerInputDevice(device);
 auto settle=[] { QEventLoop loop;QTimer::singleShot(40,&loop,&QEventLoop::quit);loop.exec(); };
 const QPoint origin=content->viewport()->mapToGlobal(content->viewport()->rect().center()+QPoint(0,70));
 auto handle=dialog->windowHandle();
 for(int i=0;i<=6;++i) {
  QWindowSystemInterface::TouchPoint point;point.id=0;point.pressure=i==6?0:1;
  point.area=QHighDpi::toNativePixels(QRectF(origin-QPoint(0,i*22),QSize(6,6)),handle);
  point.state=i==0?QEventPoint::State::Pressed:i==6?QEventPoint::State::Released:QEventPoint::State::Updated;
  QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(handle,device,{point});settle();
 }
 QScroller::scroller(content->viewport())->stop();
 check("window routed touch scrolls update text",content->verticalScrollBar()->value()>0);
 check("update touch never draws on underlying canvas",UBApplication::undoStack->index()==undoBefore && !UBApplication::boardController->controlView()->classroomGestureActive());
 content->verticalScrollBar()->setValue(20);const int position=content->verticalScrollBar()->value();
 UpdateDialogTestAccess::state(controller,false,false,PDFBOARD_UPDATE_SEQUENCE,notes,longPath);
 check("unchanged background refresh preserves reading position",content->verticalScrollBar()->value()==position);
 dialog->grab().save(directory+"/update-scroll-window.png");
 dialog->close();QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);controller->showDialog();QApplication::processEvents();
 dialog=UBApplication::mainWindow->findChild<QDialog*>("pdfBoardUpdateDialog");
 content=dialog->findChild<QPlainTextEdit*>("updateContent");
 check("reopened update window starts at top",content->verticalScrollBar()->value()==0);
 check("update window frame fits available screen",dialog->screen()->availableGeometry().contains(dialog->frameGeometry()));
 UpdateDialogTestAccess::state(controller,false,false,0,QString(),QStringLiteral("当前版本"));dialog->close();QApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
}
