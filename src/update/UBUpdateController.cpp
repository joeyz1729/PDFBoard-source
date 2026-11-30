// SPDX-License-Identifier: GPL-3.0-only
#include "UBUpdateController.h"
#include "UpdateDownload.h"
#include "UpdateStartup.h"
#include "UpdateDialog.h"
#include "core/UBApplication.h"
#include "core/UBSettings.h"
#include "core/UBPDFBoardVersion.h"
#include "gui/UBPDFBoardTheme.h"
#include <QtConcurrent>
#include <QtNetwork>
#include <QtWidgets>
#include <QtEndian>
namespace {
constexpr int CurrentSequence=PDFBOARD_UPDATE_SEQUENCE;
QString root(){return QCoreApplication::applicationDirPath();}
QString cache(){return UBSettings::userDataDirectory()+"/updates";}
QString prepareRunner(){
 const auto destination=PDFUpdate::work(root())+"/runner";PDFUpdate::plainDirectory(destination);QDir().mkpath(destination);
 for(const auto& name:QStringList{"PDFBoardUpdater.exe","Qt6Core.dll","icuin74.dll","icuuc74.dll","icudt74.dll","zlib1.dll","double-conversion.dll","pcre2-16.dll","zstd.dll","concrt140.dll","msvcp140.dll","msvcp140_1.dll","msvcp140_2.dll","vcruntime140.dll","vcruntime140_1.dll"}){
  QString source=root()+"/"+name;if(!QFileInfo::exists(source)){if(name=="PDFBoardUpdater.exe"||name=="Qt6Core.dll"||name.startsWith("icu")||name=="zlib1.dll"||name=="double-conversion.dll"||name=="pcre2-16.dll"||name=="zstd.dll")throw QStringLiteral("缺少更新器文件，请使用完整便携包");continue;}
  QString target=destination+"/"+name;if(PDFUpdate::hashFile(source)==PDFUpdate::hashFile(target))continue;
  if(QFileInfo::exists(target))PDFUpdate::require(QFile::remove(target),QStringLiteral("更新器仍在运行"));PDFUpdate::require(QFile::copy(source,target),QStringLiteral("程序目录不可写，请将软件复制到本机可写目录"));
 }
 return destination+"/PDFBoardUpdater.exe";
}
}
UBUpdateController::UBUpdateController(QWidget* window,QSettings* settings):QObject(window),mWindow(window),mSettings(settings){
 setObjectName("pdfBoardUpdater");
 if(auto menu=window->findChild<QMenu*>("pdfBoardFileMenu")){mAction=menu->addAction(QStringLiteral("检查软件更新…"),this,[this]{showDialog();});mAction->setObjectName("checkPDFBoardUpdates");}
 // The UI is constructed; acknowledge on the first event-loop turn, not a second later.
 QTimer::singleShot(0,this,[]{try{PDFUpdate::acknowledgeStartup(root(),PDFBOARD_VERSION,QCoreApplication::arguments());}
     catch(const QString& error){qWarning().noquote()<<"Update startup confirmation:"<<error;}});
 auto timer=new QTimer(this);timer->setInterval(6*60*60*1000);connect(timer,&QTimer::timeout,this,[this]{if(mSettings->value("Updates/AutoCheck",true).toBool())check();});
 if(!UBSettings::userDataDirectory().endsWith("/lasso-test-data",Qt::CaseInsensitive)&&!QCoreApplication::arguments().contains("--shutdown-after-tests")){
  timer->start();QTimer::singleShot(30000,this,[this]{if(mSettings->value("Updates/AutoCheck",true).toBool())check();});
 }
 display(QStringLiteral("当前版本：")+PDFBOARD_VERSION);
 connect(qApp,&QCoreApplication::aboutToQuit,this,[this]{if(mStop)mStop->store(true);});
}
void UBUpdateController::display(const QString& s){mText=s;if(mAction)mAction->setText(mResult.ready?QStringLiteral("更新已准备好…"):QStringLiteral("软件更新…"));emit statusChanged(s);refresh();}
void UBUpdateController::refresh(){if(!mDialog)return;mCheck->setEnabled(!mBusy);mDownload->setEnabled(!mBusy&&mResult.manifest.sequence>CurrentSequence&&!mResult.ready);mInstall->setEnabled(!mBusy&&mResult.ready);mCancel->setVisible(mBusy);
 mDialog->setContent(mText+QStringLiteral("\n\n后台下载不会改变正在使用的版本。更新并重启前会提醒保存，断网或取消不影响上课。\n\n")+mResult.manifest.notes);mDialog->refreshButtons();}
void UBUpdateController::showDialog(){
 if(mDialog){mDialog->show();mDialog->raise();return;}
 mDialog=new PDFBoardUpdateDialog(mWindow);mDialog->setStyleSheet(PDFBoardTheme::controls());
 mCheck=new QPushButton(QStringLiteral("检查更新"),mDialog);mDownload=new QPushButton(QStringLiteral("下载更新"),mDialog);mInstall=new QPushButton(QStringLiteral("更新并重启"),mDialog);mInstall->setObjectName("primaryAction");mCancel=new QPushButton(QStringLiteral("暂停"),mDialog);
 mCheck->setObjectName("updateCheck");mDownload->setObjectName("updateDownload");mCancel->setObjectName("updatePause");
 for(auto b:{mCheck,mDownload,mInstall,mCancel}){b->setMinimumHeight(44);b->setAutoDefault(false);}
 mDialog->setButtons({mCheck,mDownload,mInstall,mCancel});
 connect(mCheck,&QPushButton::clicked,this,[this]{check(true);});connect(mDownload,&QPushButton::clicked,this,&UBUpdateController::download);connect(mInstall,&QPushButton::clicked,this,&UBUpdateController::installRequested);connect(mCancel,&QPushButton::clicked,this,[this]{if(mStop)mStop->store(true);});
 connect(mDialog,&QObject::destroyed,this,[this]{mDialog=nullptr;mCheck=nullptr;mDownload=nullptr;mInstall=nullptr;mCancel=nullptr;});
 refresh();mDialog->show();
}
void UBUpdateController::check(bool manual){start(false,manual);}
void UBUpdateController::download(){start(true,true);}
void UBUpdateController::start(bool fetch,bool manual){
 if(mBusy)return;mBusy=true;mManual=manual;mStop=std::make_shared<std::atomic_bool>(false);auto stop=mStop;const QString installedRoot=root(),cacheRoot=cache();
 display(fetch?QStringLiteral("正在后台下载变化文件…"):QStringLiteral("正在检查更新…"));
 mWatcher=new QFutureWatcher<Result>(this);auto watcher=mWatcher;
 connect(watcher,&QFutureWatcher<Result>::finished,this,[this,watcher,fetch]{
  auto result=watcher->result();watcher->deleteLater();mWatcher=nullptr;mBusy=false;
  if(result.cancelled){display(QStringLiteral("已暂停，稍后可继续下载"));return;}
  if(!result.error.isEmpty()){display(result.error+QStringLiteral("；当前版本仍可使用。"));return;}
  mResult=result;
  if(result.manifest.sequence<=CurrentSequence){display(QStringLiteral("当前已是最新推荐版本：")+PDFBOARD_VERSION);return;}
  display(result.ready?QStringLiteral("更新 %1 已准备好，可在课后重启安装。").arg(result.manifest.version):QStringLiteral("发现 %1，需要下载约 %2 MB。").arg(result.manifest.version).arg(result.bytes/1048576.,0,'f',1));
  if(!fetch&&mSettings->value("Updates/AutoDownload",true).toBool())QTimer::singleShot(0,this,[this]{start(true,false);});
 });
 watcher->setFuture(QtConcurrent::run([installedRoot,cacheRoot,stop,fetch]{Result result;
  try{QNetworkAccessManager net;QDir().mkpath(cacheRoot);auto latest=cacheRoot+"/latest.download";PDFUpdate::downloadFile(net,QUrl(PDFUpdate::Origin+"channels/stable.json"),latest,8*1024*1024,stop,false);auto m=PDFUpdate::parse(PDFUpdate::read(latest));result.manifest=m;if(m.sequence<=CurrentSequence)return result;
   auto stage=cacheRoot+"/"+QString::number(m.sequence);result.stage=stage;PDFUpdate::write(stage+"/manifest.json",m.envelope);
   QList<PDFUpdate::File> needed;for(const auto& f:m.files){if(stop->load())throw QStringLiteral("已暂停");PDFUpdate::noLinks(installedRoot,f.path);if(PDFUpdate::hashFile(installedRoot+"/"+f.path)==f.hash)continue;auto final=stage+"/files/"+f.path;if(PDFUpdate::hashFile(final)==f.hash)continue;needed.append(f);result.bytes+=f.packedSize;}
   if(!fetch)return result;
   QStorageInfo storage(cacheRoot);qint64 required=32*1024*1024;for(const auto& f:needed)required+=f.size+f.packedSize;PDFUpdate::require(!storage.isValid()||storage.bytesAvailable()>required,QStringLiteral("缓存磁盘空间不足"));
   for(const auto& f:needed){if(stop->load())throw QStringLiteral("已暂停");auto packed=stage+"/blobs/"+QString::fromLatin1(f.packedHash)+".qz";
    if(PDFUpdate::hashFile(packed)!=f.packedHash){PDFUpdate::downloadFile(net,QUrl(PDFUpdate::Origin+"blobs/"+QString::fromLatin1(f.packedHash)+".qz"),packed,f.packedSize,stop,true);if(PDFUpdate::hashFile(packed)!=f.packedHash){QFile::remove(packed);throw QStringLiteral("下载文件校验失败，已丢弃损坏数据");}}
    auto compressed=PDFUpdate::read(packed,512LL*1024*1024);PDFUpdate::require(compressed.size()>=4&&qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(compressed.constData()))==quint64(f.size),QStringLiteral("压缩文件大小不匹配"));auto bytes=qUncompress(compressed);
    PDFUpdate::require(bytes.size()==f.size&&QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()==f.hash,QStringLiteral("解压后文件校验失败"));PDFUpdate::write(stage+"/files/"+f.path,bytes);
   }
   result.ready=true;
  }catch(const QString& e){result.error=e;result.cancelled=stop->load();}return result;
 }));
}
void UBUpdateController::installRequested(){if(!mResult.ready||mBusy)return;mInstallRequested=true;mWindow->close();mInstallRequested=false;}
bool UBUpdateController::prepareClose(){
 // A deliberate, save-confirmed close is also proof that the UI initialized.
 // Persist it synchronously before exit, even if the queued startup callback has not run.
 try{PDFUpdate::acknowledgeStartup(root(),PDFBOARD_VERSION,QCoreApplication::arguments());}
 catch(const QString& error){QMessageBox::warning(mWindow,QStringLiteral("更新确认未完成"),error+QStringLiteral("\n暂未关闭软件，请检查程序目录写入权限后重试，避免被误判为启动失败。"));return false;}
 if(!mInstallRequested)return true;
 try{auto path=prepareRunner();QProcess process;process.setProgram(path);process.setArguments({"--root",root(),"--stage",mResult.stage,"--parent",QString::number(QCoreApplication::applicationPid())});process.setWorkingDirectory(QFileInfo(path).absolutePath());PDFUpdate::require(process.startDetached(),QStringLiteral("无法启动更新器"));return true;}
 catch(const QString& e){QMessageBox::warning(mWindow,QStringLiteral("暂时无法更新"),e+QStringLiteral("\n软件将继续保持打开。"));return false;}
}
bool UBUpdateController::recoverStartup(){
 QJsonObject j;try{j=PDFUpdate::journal(root());}catch(const QString&){return false;}if(!PDFUpdate::pending(j))return false;
 if(j["state"]=="starting"&&QCoreApplication::arguments().contains("--pdfboard-update-probe="+j["token"].toString()))return false;
 auto exe=PDFUpdate::work(root())+"/runner/PDFBoardUpdater.exe";
 if(QFileInfo::exists(exe)&&QProcess::startDetached(exe,{"--root",root(),"--recover","--parent",QString::number(QCoreApplication::applicationPid())},QFileInfo(exe).absolutePath()))return true;
 QMessageBox::warning(nullptr,QStringLiteral("更新恢复"),QStringLiteral("上次更新未完成，自动恢复程序无法启动。请保留 .pdfboard-update/backup 目录，并使用完整便携包修复程序。"));return true;
}
