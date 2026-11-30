// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QtCore>
#include <windows.h>
#include <bcrypt.h>
#include "UpdatePublicKey.h"
namespace PDFUpdate {
inline const QString Origin=QStringLiteral("https://pdfboard-updates-1342954620.cos.ap-chongqing.myqcloud.com/updates/v1/");
inline void require(bool ok,const QString& message){if(!ok)throw message;}
inline QByteArray read(const QString& path,qint64 limit=8*1024*1024){QFile f(path);require(f.open(QIODevice::ReadOnly),QStringLiteral("无法读取文件：")+QFileInfo(path).fileName());require(f.size()<=limit,QStringLiteral("文件超出大小限制"));return f.readAll();}
inline void write(const QString& path,const QByteArray& bytes){require(QDir().mkpath(QFileInfo(path).absolutePath()),QStringLiteral("无法创建更新目录"));QSaveFile f(path);require(f.open(QIODevice::WriteOnly)&&f.write(bytes)==bytes.size()&&f.commit(),QStringLiteral("无法保存更新文件，请检查空间和权限"));}
inline QByteArray hashFile(const QString& path){QFile f(path);if(!f.open(QIODevice::ReadOnly))return {};QCryptographicHash h(QCryptographicHash::Sha256);if(!h.addData(&f))return {};return h.result().toHex();}
inline bool safePath(const QString& path){
 if(path.isEmpty()||path.size()>240||path.contains('\\')||path.contains(':')||path.startsWith('/')||path.contains(QChar(0)))return false;
 const auto parts=path.split('/');for(const auto& p:parts){if(p.isEmpty()||p=="."||p==".."||p.endsWith('.')||p.endsWith(' ')||p.startsWith('.'))return false; if(p.contains(QRegularExpression("[<>\"|?*\\x00-\\x1f]")))return false; if(QRegularExpression("^(CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])(?:\\.|$)",QRegularExpression::CaseInsensitiveOption).match(p).hasMatch())return false;}
 return !path.endsWith(".config",Qt::CaseInsensitive) && path!="build-manifest.json" && !path.endsWith(".pdf",Qt::CaseInsensitive) && !path.endsWith(".ubz",Qt::CaseInsensitive) && !path.endsWith(".dpapi",Qt::CaseInsensitive) && !path.endsWith(".ini",Qt::CaseInsensitive);
}
inline void noLinks(const QString& root,const QString& relative){
 require(safePath(relative),QStringLiteral("更新路径不安全"));QString path=QDir(root).absolutePath();
 const auto check=[](const QString& p){DWORD a=GetFileAttributesW(reinterpret_cast<LPCWSTR>(p.utf16()));require(a==INVALID_FILE_ATTRIBUTES||!(a&FILE_ATTRIBUTE_REPARSE_POINT),QStringLiteral("更新目录不能含链接或目录联接"));};check(path);
 for(const auto& part:relative.split('/')){path+='/'+part;check(path);}
}
inline bool verifySignature(const QByteArray& payload,const QByteArray& signature){
 BCRYPT_ALG_HANDLE alg=nullptr;BCRYPT_KEY_HANDLE key=nullptr;bool ok=false;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_RSA_ALGORITHM,nullptr,0)<0)return false;
 const auto mod=QByteArray::fromHex(PDFBOARD_UPDATE_RSA_MODULUS);BCRYPT_RSAKEY_BLOB header={BCRYPT_RSAPUBLIC_MAGIC,ULONG(mod.size()*8),3,ULONG(mod.size()),0,0};
 QByteArray blob(reinterpret_cast<const char*>(&header),sizeof(header));blob+=QByteArray::fromHex("010001");blob+=mod;
 if(BCryptImportKeyPair(alg,nullptr,BCRYPT_RSAPUBLIC_BLOB,&key,reinterpret_cast<PUCHAR>(blob.data()),ULONG(blob.size()),0)>=0){
  auto digest=QCryptographicHash::hash(payload,QCryptographicHash::Sha256);BCRYPT_PKCS1_PADDING_INFO info={BCRYPT_SHA256_ALGORITHM};
  ok=BCryptVerifySignature(key,&info,reinterpret_cast<PUCHAR>(digest.data()),ULONG(digest.size()),reinterpret_cast<PUCHAR>(const_cast<char*>(signature.constData())),ULONG(signature.size()),BCRYPT_PAD_PKCS1)>=0;
 }
 if(key)BCryptDestroyKey(key);BCryptCloseAlgorithmProvider(alg,0);return ok;
}
struct File{QString path;QByteArray hash,packedHash;qint64 size=0,packedSize=0;};
struct Manifest{QString version,notes;int sequence=0;QList<File> files;QByteArray envelope;};
inline Manifest parse(const QByteArray& envelope){
 require(envelope.size()<=8*1024*1024,QStringLiteral("更新清单过大"));auto outer=QJsonDocument::fromJson(envelope).object();auto payload=QByteArray::fromBase64(outer["payload"].toString().toLatin1());auto signature=QByteArray::fromBase64(outer["signature"].toString().toLatin1());
 require(verifySignature(payload,signature),QStringLiteral("更新签名验证失败，已停止更新"));auto json=QJsonDocument::fromJson(payload).object();
 Manifest m;m.envelope=envelope;m.version=json["version"].toString();m.sequence=json["sequence"].toInt();m.notes=json["notes"].toString();
 require(json["schema"].toInt()==1&&json["platform"]=="windows-x64"&&m.sequence>0&&m.sequence<10000000&&QRegularExpression("^[0-9A-Za-z.+-]{1,60}$").match(m.version).hasMatch(),QStringLiteral("不支持的更新版本"));
 auto files=json["files"].toArray();require(!files.isEmpty()&&files.size()<20000,QStringLiteral("更新文件列表无效"));QSet<QString> names;bool main=false,updater=false;qint64 total=0;
 for(const auto& v:files){auto o=v.toObject();File f;f.path=o["path"].toString();f.hash=o["sha256"].toString().toLatin1();f.packedHash=o["packedSha256"].toString().toLatin1();f.size=qint64(o["size"].toDouble(-1));f.packedSize=qint64(o["packedSize"].toDouble(-1));
  require(safePath(f.path)&&!names.contains(f.path.toLower()),QStringLiteral("清单包含非法或重复路径"));names.insert(f.path.toLower());
  require(QRegularExpression("^[0-9a-f]{64}$").match(QString(f.hash)).hasMatch()&&QRegularExpression("^[0-9a-f]{64}$").match(QString(f.packedHash)).hasMatch()&&f.size>=0&&f.size<=512LL*1024*1024&&f.packedSize>=4&&f.packedSize<=512LL*1024*1024,QStringLiteral("更新文件校验信息无效"));
  total+=f.size;require(total<=4LL*1024*1024*1024,QStringLiteral("更新总大小超出限制"));main|=f.path=="PDFBoard.exe";updater|=f.path=="PDFBoardUpdater.exe";m.files.append(f);
 }
 require(main&&updater,QStringLiteral("更新清单缺少必要程序"));return m;
}
inline void plainDirectory(const QString& path){
 QString p=QFileInfo(path).absoluteFilePath();for(;;){DWORD a=GetFileAttributesW(reinterpret_cast<LPCWSTR>(p.utf16()));require(a==INVALID_FILE_ATTRIBUTES||!(a&FILE_ATTRIBUTE_REPARSE_POINT),QStringLiteral("更新目录不能含链接"));QString parent=QFileInfo(p).absolutePath();if(parent==p)break;p=parent;}
}
inline QString work(const QString& root){auto p=QDir(root).filePath(".pdfboard-update");plainDirectory(p);return p;}
inline QJsonObject journal(const QString& root){QFile f(work(root)+"/transaction.json");if(!f.exists())return {};require(f.open(QIODevice::ReadOnly),QStringLiteral("无法读取更新恢复记录"));auto doc=QJsonDocument::fromJson(f.readAll());require(doc.isObject()&&!doc.object()["state"].toString().isEmpty(),QStringLiteral("更新恢复记录损坏，请保留备份并使用恢复工具"));return doc.object();}
inline void saveJournal(const QString& root,const QJsonObject& o){write(work(root)+"/transaction.json",QJsonDocument(o).toJson(QJsonDocument::Compact));}
inline bool pending(const QJsonObject& j){return QStringList{"installing","starting","rollback-needed"}.contains(j["state"].toString());}
inline void rollback(const QString& root,QJsonObject& j){
 plainDirectory(work(root)+"/backup");const auto entries=j["entries"].toArray();for(qsizetype i=entries.size();i-->0;){auto e=entries[i].toObject();const auto path=e["path"].toString();noLinks(root,path);auto target=QDir(root).filePath(path),backup=work(root)+"/backup/"+path;noLinks(work(root)+"/backup",path);
  if(QFileInfo::exists(backup)){if(QFileInfo::exists(target))require(QFile::remove(target),QStringLiteral("恢复旧版时文件仍被占用"));require(QDir().mkpath(QFileInfo(target).absolutePath())&&QFile::rename(backup,target),QStringLiteral("无法恢复旧版文件"));}
  else if(!e["hadOld"].toBool()&&QFileInfo::exists(target))require(QFile::remove(target),QStringLiteral("无法移除未完成的新文件"));
 }
 j["state"]="rolledback";saveJournal(root,j);
}
inline void install(const QString& root,const QString& stage,const Manifest& m){
 auto prior=journal(root);require(!pending(prior),QStringLiteral("上次更新尚未完成"));
 const auto base=work(root);require(QDir().mkpath(base),QStringLiteral("程序目录不可写"));
 // Verify all new bytes before touching any installed file.
 QHash<QString,QByteArray> expected;for(const auto& f:m.files)expected.insert(f.path,f.hash);qint64 required=32*1024*1024;QJsonArray entries;for(const auto& f:m.files){noLinks(root,f.path);if(hashFile(QDir(root).filePath(f.path))==f.hash)continue;required+=f.size;noLinks(stage+"/files",f.path);auto candidate=stage+"/files/"+f.path;require(hashFile(candidate)==f.hash&&QFileInfo(candidate).size()==f.size,QStringLiteral("待安装文件校验失败：")+f.path);entries.append(QJsonObject{{"path",f.path},{"hadOld",QFileInfo::exists(QDir(root).filePath(f.path))}});}
 QStorageInfo disk(root);require(!disk.isValid()||disk.bytesAvailable()>required,QStringLiteral("安装磁盘空间不足"));
 // Only this updater owns the backup tree. Refuse reparse points before recursive removal.
 auto backup=base+"/backup";plainDirectory(backup);if(QDir(backup).exists()){QDirIterator it(backup,QDir::AllEntries|QDir::NoDotAndDotDot,QDirIterator::Subdirectories);while(it.hasNext()){it.next();require(!(GetFileAttributesW(reinterpret_cast<LPCWSTR>(it.filePath().utf16()))&FILE_ATTRIBUTE_REPARSE_POINT),QStringLiteral("备份目录包含链接"));}require(QDir(backup).removeRecursively(),QStringLiteral("无法清理上一份更新备份"));}
 QJsonObject j{{"state","installing"},{"version",m.version},{"sequence",m.sequence},{"token",QUuid::createUuid().toString(QUuid::WithoutBraces)},{"entries",QJsonArray()}};saveJournal(root,j);
 try{for(const auto& v:entries){auto e=v.toObject();auto path=e["path"].toString(),target=QDir(root).filePath(path),old=backup+"/"+path;
   auto completed=j["entries"].toArray();completed.append(e);j["entries"]=completed;saveJournal(root,j);
   if(e["hadOld"].toBool()){require(QDir().mkpath(QFileInfo(old).absolutePath())&&QFile::rename(target,old),QStringLiteral("文件被占用或目录不可写：")+path);}
   require(QDir().mkpath(QFileInfo(target).absolutePath())&&QFile::copy(stage+"/files/"+path,target),QStringLiteral("安装文件失败：")+path);
   require(hashFile(target)==expected.value(path),QStringLiteral("安装后校验失败"));
  }
  j["state"]="starting";saveJournal(root,j);
 }catch(const QString&){rollback(root,j);throw;}
}
}
