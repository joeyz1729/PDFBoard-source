// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "UpdateCore.h"
namespace PDFUpdate {
// Only the fully initialized application may acknowledge its own launch token.
inline bool acknowledgeStartup(const QString& root,const QString& version,const QStringList& arguments){
 bool probe=false;for(const auto& arg:arguments)probe|=arg.startsWith("--pdfboard-update-probe=");
 if(!probe)return false;
 const auto j=journal(root);const auto token=j["token"].toString();
 if(j["state"]!="starting" || j["version"]!=version || token.isEmpty()
    || !arguments.contains("--pdfboard-update-probe="+token))return false;
 // Older updaters hold a read handle during every polling wait. On Windows that
 // blocks QSaveFile's atomic replacement even though ordinary writes are allowed.
 // This disposable acknowledgement may be observed partially: readers reject
 // incomplete JSON/token pairs and retry. Never use this for manifests/journals.
 const auto bytes=QJsonDocument(QJsonObject{{"token",token},{"version",version}}).toJson();
 QFile health(work(root)+"/health.json");
 require(health.open(QIODevice::WriteOnly|QIODevice::Truncate)
         && health.write(bytes)==bytes.size() && health.flush(),
         QStringLiteral("无法写入启动确认：")+health.errorString());
 health.close();
 return true;
}
}
