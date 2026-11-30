// SPDX-License-Identifier: GPL-3.0-only
#include "update/UpdateCore.h"
static void notify(const QString& text){if(QCoreApplication::arguments().contains("--quiet")){qWarning().noquote()<<text;return;}MessageBoxW(nullptr,reinterpret_cast<LPCWSTR>(text.utf16()),L"PDFBoard 更新",MB_OK|MB_ICONINFORMATION);}
int main(int argc,char** argv){
 QCoreApplication app(argc,argv);auto args=app.arguments();
 auto value=[&](const QString& key){int i=args.indexOf(key);return i>=0&&i+1<args.size()?args[i+1]:QString();};
 const auto root=QDir(value("--root")).absolutePath(),stage=value("--stage");
 if(value("--root").isEmpty())return 2;
 QLockFile lock(PDFUpdate::work(root)+"/installer.lock");lock.setStaleLockTime(0);if(!lock.tryLock())return 3;
 bool parentExited=false;
 try{
  const DWORD pid=value("--parent").toULong();
  if(pid){HANDLE h=OpenProcess(SYNCHRONIZE,FALSE,pid);if(!h)PDFUpdate::require(GetLastError()==ERROR_INVALID_PARAMETER,QStringLiteral("无法确认旧程序已经退出"));if(h){auto result=WaitForSingleObject(h,300000);CloseHandle(h);PDFUpdate::require(result==WAIT_OBJECT_0,QStringLiteral("程序尚未退出，更新已取消"));}}
  parentExited=true;
  if(args.contains("--recover")){
   auto j=PDFUpdate::journal(root);if(PDFUpdate::pending(j))PDFUpdate::rollback(root,j);
   QProcess::startDetached(root+"/PDFBoard.exe",{},root);return 0;
  }
  auto manifest=PDFUpdate::parse(PDFUpdate::read(stage+"/manifest.json"));
  PDFUpdate::install(root,stage,manifest);
  auto j=PDFUpdate::journal(root);const auto token=j["token"].toString();
  QProcess child;child.setProgram(root+"/PDFBoard.exe");child.setArguments({"--pdfboard-update-probe="+token});child.setWorkingDirectory(root);
  qint64 childPid=0;PDFUpdate::require(child.startDetached(&childPid),QStringLiteral("新版未能启动"));
  HANDLE process=OpenProcess(SYNCHRONIZE,FALSE,DWORD(childPid));
  QElapsedTimer clock;clock.start();bool healthy=false,exited=false;
  while(clock.elapsed()<90000){QFile f(PDFUpdate::work(root)+"/health.json");if(f.open(QIODevice::ReadOnly)){auto health=QJsonDocument::fromJson(f.readAll()).object();f.close();healthy=health["token"]==token&&health["version"]==manifest.version;if(healthy)break;}
   if(process&&WaitForSingleObject(process,300)==WAIT_OBJECT_0){exited=true;break;}if(!process)QThread::msleep(300);
  }
  if(process)CloseHandle(process);
  // The application may exit immediately after acknowledging healthy startup.
  if(!healthy){QFile f(PDFUpdate::work(root)+"/health.json");if(f.open(QIODevice::ReadOnly)){auto h=QJsonDocument::fromJson(f.readAll()).object();healthy=h["token"]==token&&h["version"]==manifest.version;}}
  if(healthy){j["state"]="healthy";PDFUpdate::saveJournal(root,j);PDFUpdate::write(PDFUpdate::work(root)+"/installed.json",QJsonDocument(QJsonObject{{"sequence",manifest.sequence},{"version",manifest.version}}).toJson());return 0;}
  if(exited){PDFUpdate::rollback(root,j);QProcess::startDetached(root+"/PDFBoard.exe",{},root);notify(QStringLiteral("新版启动失败，已恢复上一版本。"));return 4;}
  j["state"]="rollback-needed";PDFUpdate::saveJournal(root,j);
  notify(QStringLiteral("新版尚未确认启动完成。为避免丢失内容，没有强行关闭程序。请保存并退出；下次打开时会恢复上一版本。"));return 5;
 }catch(const QString& error){
  auto j=PDFUpdate::journal(root);if(PDFUpdate::pending(j)){try{PDFUpdate::rollback(root,j);}catch(const QString& restore){notify(error+"\n"+restore+QStringLiteral("\n旧文件保留在程序目录 .pdfboard-update/backup 中。"));return 6;}}
  if(parentExited && !PDFUpdate::pending(j))QProcess::startDetached(root+"/PDFBoard.exe",{},root);
  notify(QStringLiteral("更新没有完成：\n")+error+QStringLiteral("\n原有文件仍保留，请继续使用原版本或重试。"));return 1;
 }
}
