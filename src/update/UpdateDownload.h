#pragma once
#include "UpdateCore.h"
#include <QtNetwork>
#include <atomic>
#include <memory>
namespace PDFUpdate {
inline void downloadFile(QNetworkAccessManager& net,const QUrl& url,const QString& path,qint64 maximum,const std::shared_ptr<std::atomic_bool>& stop,bool resume){
 PDFUpdate::require(url.scheme()=="https"&&url.toString().startsWith(PDFUpdate::Origin),QStringLiteral("更新地址不受信任"));
 QDir().mkpath(QFileInfo(path).absolutePath());QFile file(path);qint64 offset=resume?QFileInfo(path).size():0;if(offset<0||offset>=maximum)offset=0;
 PDFUpdate::require(file.open(QIODevice::WriteOnly|(offset?QIODevice::Append:QIODevice::Truncate)),QStringLiteral("无法写入下载缓存"));
 QNetworkRequest req(url);req.setTransferTimeout(20000);req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);req.setRawHeader("Accept-Encoding","identity");if(offset)req.setRawHeader("Range","bytes="+QByteArray::number(offset)+"-");
 auto reply=net.get(req);QEventLoop loop;QTimer cancel;cancel.setInterval(150);bool headers=false,failed=false;
 auto drain=[&]{
  if(!headers){int status=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();if(!status)return;
   if(status==200){if(offset){file.resize(0);file.seek(0);offset=0;}}
   else if(status==206&&offset){if(!reply->rawHeader("Content-Range").startsWith("bytes "+QByteArray::number(offset)+"-")){failed=true;reply->abort();return;}}
   else{failed=true;reply->abort();return;}headers=true;
  }
  const auto bytes=reply->readAll();if(file.size()+bytes.size()>maximum||file.write(bytes)!=bytes.size()){failed=true;reply->abort();}
 };
 QObject::connect(reply,&QNetworkReply::readyRead,&loop,drain);QObject::connect(reply,&QNetworkReply::finished,&loop,&QEventLoop::quit);
 QObject::connect(&cancel,&QTimer::timeout,&loop,[&]{if(stop->load())reply->abort();});cancel.start();loop.exec();if(reply->error()==QNetworkReply::NoError)drain();file.close();
 const bool ok=!failed&&headers&&reply->error()==QNetworkReply::NoError;delete reply;
 if(stop->load())throw QStringLiteral("已暂停下载");PDFUpdate::require(ok,QStringLiteral("下载中断或网络不可用，已保留可续传数据"));
}
}
