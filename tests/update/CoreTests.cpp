// SPDX-License-Identifier: GPL-3.0-only
#include "update/UpdateCore.h"
int main(int argc,char** argv){QCoreApplication app(argc,argv);QJsonArray results;int failures=0;
 auto check=[&](const char* name,bool ok){results.append(QJsonObject{{"name",name},{"passed",ok}});if(!ok)++failures;};
 try {
 for(const auto& path:QStringList{"../x","a/../../x","/x","a\\b","C:x","a//x","CON.txt","NUL","a.","a ","user.pdf","secret.dpapi",".pdfboard-update/x"})check(qPrintable("reject "+path),!PDFUpdate::safePath(path));
 check("ordinary managed path accepted",PDFUpdate::safePath("resources/poppler-data/cMap/Adobe-GB1/GBK-EUC-H"));
 auto envelope=PDFUpdate::read(app.arguments().at(1));auto manifest=PDFUpdate::parse(envelope);check("native RSA signature verifies",manifest.sequence==app.arguments().value(3,"9").toInt());
 auto tampered=QJsonDocument::fromJson(envelope).object();auto payload=QByteArray::fromBase64(tampered["payload"].toString().toLatin1());payload.append(' ');tampered["payload"]=QString::fromLatin1(payload.toBase64());bool rejected=false;try{PDFUpdate::parse(QJsonDocument(tampered).toJson());}catch(const QString&){rejected=true;}check("modified signed payload rejected",rejected);
 QTemporaryDir dir;auto root=dir.path()+"/app",stage=dir.path()+"/stage";QDir().mkpath(root);
 PDFUpdate::write(root+"/PDFBoard.exe","old app");PDFUpdate::write(root+"/PDFBoardUpdater.exe","old updater");PDFUpdate::write(root+"/lesson.pdf","teacher pdf");PDFUpdate::write(root+"/settings.ini","teacher settings");
 PDFUpdate::Manifest m;m.version="test.9";m.sequence=9;
 for(const auto& name:QStringList{"PDFBoard.exe","PDFBoardUpdater.exe","new.dll"}){QByteArray data="new "+name.toUtf8();PDFUpdate::write(stage+"/files/"+name,data);PDFUpdate::File f;f.path=name;f.hash=QCryptographicHash::hash(data,QCryptographicHash::Sha256).toHex();f.size=data.size();m.files.append(f);}
 PDFUpdate::install(root,stage,m);check("install updates all files",PDFUpdate::read(root+"/PDFBoard.exe")=="new PDFBoard.exe"&&QFileInfo::exists(root+"/new.dll"));check("transaction waits for health",PDFUpdate::journal(root)["state"]=="starting");
 auto j=PDFUpdate::journal(root);PDFUpdate::rollback(root,j);check("rollback restores originals and removes new files",PDFUpdate::read(root+"/PDFBoard.exe")=="old app"&&PDFUpdate::read(root+"/PDFBoardUpdater.exe")=="old updater"&&!QFileInfo::exists(root+"/new.dll"));PDFUpdate::rollback(root,j);check("rollback is idempotent",PDFUpdate::read(root+"/PDFBoard.exe")=="old app");
 QString locked=root+"/PDFBoardUpdater.exe";HANDLE h=CreateFileW(reinterpret_cast<LPCWSTR>(locked.utf16()),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);rejected=false;try{PDFUpdate::install(root,stage,m);}catch(const QString&){rejected=true;}CloseHandle(h);check("locked second file rolls back first replacement",rejected&&PDFUpdate::read(root+"/PDFBoard.exe")=="old app"&&PDFUpdate::read(root+"/PDFBoardUpdater.exe")=="old updater");
 PDFUpdate::write(stage+"/files/PDFBoardUpdater.exe","bad");rejected=false;try{PDFUpdate::install(root,stage,m);}catch(const QString&){rejected=true;}check("corrupt staging rejected before any replacement",rejected&&PDFUpdate::read(root+"/PDFBoard.exe")=="old app");
 check("user PDF and settings untouched",PDFUpdate::read(root+"/lesson.pdf")=="teacher pdf"&&PDFUpdate::read(root+"/settings.ini")=="teacher settings");
 }catch(const QString& e){results.append(QJsonObject{{"unexpected",e}});++failures;}
 PDFUpdate::write(app.arguments().at(2),QJsonDocument(QJsonObject{{"failures",failures},{"checks",results}}).toJson());return failures?1:0;
}
