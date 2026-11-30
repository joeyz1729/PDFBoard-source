#include "update/UpdateStartup.h"
int main(int argc,char** argv){
 QCoreApplication app(argc,argv);QTemporaryDir temp;const auto root=temp.path();int failures=0;
 auto check=[&](const char* name,bool ok){qInfo()<<name<<ok;if(!ok)++failures;};
 try{
  QJsonObject journal{{"state","starting"},{"version","test.12"},{"token","current-launch"}};
  PDFUpdate::saveJournal(root,journal);
  check("ordinary launch does not confirm update",!PDFUpdate::acknowledgeStartup(root,"test.12",{}));
  check("wrong launch token rejected",!PDFUpdate::acknowledgeStartup(root,"test.12",{"--pdfboard-update-probe=other"}));
  check("wrong executable version rejected",!PDFUpdate::acknowledgeStartup(root,"test.11",{"--pdfboard-update-probe=current-launch"}));
  check("no acknowledgement written for invalid probes",!QFileInfo::exists(PDFUpdate::work(root)+"/health.json"));
  check("immediate normal close can confirm before event loop",PDFUpdate::acknowledgeStartup(root,"test.12",{"--pdfboard-update-probe=current-launch"}));
  auto h=QJsonDocument::fromJson(PDFUpdate::read(PDFUpdate::work(root)+"/health.json")).object();
  check("confirmation identifies the running version and launch",h["version"]=="test.12" && h["token"]=="current-launch");
  check("repeated acknowledgement is safe",PDFUpdate::acknowledgeStartup(root,"test.12",{"--pdfboard-update-probe=current-launch"}));
  PDFUpdate::write(PDFUpdate::work(root)+"/health.json","{\"token\":\"previous-launch\",\"version\":\"test.11\"}");
  QFile previousHealth(PDFUpdate::work(root)+"/health.json");
  check("old updater holds previous health file open",previousHealth.open(QIODevice::ReadOnly));
  bool acknowledgedWhileReading=false;
  try{acknowledgedWhileReading=PDFUpdate::acknowledgeStartup(root,"test.12",{"--pdfboard-update-probe=current-launch"});}catch(const QString& error){qWarning()<<error;}
  check("confirm while old updater keeps read handle open",acknowledgedWhileReading);
  previousHealth.close();
  const auto confirmed=QJsonDocument::fromJson(PDFUpdate::read(PDFUpdate::work(root)+"/health.json")).object();
  check("stale confirmation replaced with current launch",confirmed["token"]=="current-launch" && confirmed["version"]=="test.12");
  const auto healthPath=QDir::toNativeSeparators(PDFUpdate::work(root)+"/health.json");
  HANDLE exclusiveReader=CreateFileW(reinterpret_cast<LPCWSTR>(healthPath.utf16()),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
  bool blockedWrite=false;
  try{PDFUpdate::acknowledgeStartup(root,"test.12",{"--pdfboard-update-probe=current-launch"});}catch(const QString&){blockedWrite=true;}
  check("genuinely denied writes remain explicit failures",exclusiveReader!=INVALID_HANDLE_VALUE && blockedWrite);
  if(exclusiveReader!=INVALID_HANDLE_VALUE)CloseHandle(exclusiveReader);
  journal["state"]="rolledback";PDFUpdate::saveJournal(root,journal);
  check("rolled back update cannot be confirmed",!PDFUpdate::acknowledgeStartup(root,"test.12",{"--pdfboard-update-probe=current-launch"}));
  PDFUpdate::write(PDFUpdate::work(root)+"/transaction.json","broken");
  check("ordinary launch ignores unrelated broken journal",!PDFUpdate::acknowledgeStartup(root,"test.12",{}));
  bool rejected=false;try{PDFUpdate::acknowledgeStartup(root,"test.12",{"--pdfboard-update-probe=current-launch"});}catch(const QString&){rejected=true;}
  check("probe cannot silently accept broken journal",rejected);
 }catch(const QString& e){qCritical()<<e;++failures;}
 return failures?1:0;
}
