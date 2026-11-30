// SPDX-License-Identifier: GPL-3.0-only
#include <Merger.h>
#include <QPdfWriter>
#include "domain/UBGraphicsPDFItem.h"
#include "adaptors/UBImportPDF.h"
#include <QMessageBox>
#include <FontInfo.h>
// Opt-in read-only batch renders using the production PDFBoard renderer.
static bool runPdfFontAudit() {
    const auto manifest=qEnvironmentVariable("PDFBOARD_FONT_AUDIT");
    if(manifest.isEmpty()) return false;
    QFile input(manifest); if(!input.open(QIODevice::ReadOnly)){QApplication::exit(4);return true;}
    const auto root=QJsonDocument::fromJson(input.readAll()).object();
    const auto output=root["output"].toString();QDir().mkpath(output);
    QJsonArray results;
    for(const auto value:root["samples"].toArray()) {
        auto sample=value.toObject();XPDFRenderer renderer(sample["copy"].toString(),false);
        sample["opened"]=renderer.isValid();QJsonArray pages;
        if (renderer.isValid()) {
            PDFDoc inspected(std::make_unique<GooString>(QFile::encodeName(sample["copy"].toString()).constData()));
            FontInfoScanner scanner(&inspected);
            QJsonArray fonts;
            for (auto info : scanner.scan(inspected.getNumPages())) {
                fonts.append(QJsonObject{{"name", info->getName() ? QString::fromStdString(*info->getName()) : QString()},
                    {"embedded", info->getEmbedded()},
                    {"file", info->getFile() ? QString::fromStdString(*info->getFile()) : QString()},
                    {"encoding", QString::fromStdString(info->getEncoding())}});
                delete info;
            }
            sample["fonts"] = fonts;
        }
        if(qEnvironmentVariableIsSet("PDFBOARD_MERGE_PROBE")) {
            try { merge_lib::Merger merger;merger.addBaseDocument(QFile::encodeName(sample["copy"].toString()).constData());sample["mergeParse"]=true; }
            catch(const std::exception& e) {sample["mergeParse"]=false;sample["mergeError"]=QString::fromLocal8Bit(e.what());}
            if(renderer.isValid()) {
                const auto norm=output+"/"+sample["id"].toString()+"-normalized.pdf";
                PDFDoc pdf(std::make_unique<GooString>(QFile::encodeName(sample["copy"].toString()).constData()));
                sample["normalizeResult"]=pdf.saveAs(GooString(QFile::encodeName(norm).constData()),writeForceRewrite);
                try { merge_lib::Merger merger;merger.addBaseDocument(QFile::encodeName(norm).constData());sample["normalizedParse"]=true; }
                catch(const std::exception& e) {sample["normalizedParse"]=false;sample["normalizedError"]=QString::fromLocal8Bit(e.what());}
            }
            results.append(sample);QFile report(output+"/merge-probe.json");report.open(QIODevice::WriteOnly);report.write(QJsonDocument(results).toJson());continue;
        }
        if(qEnvironmentVariableIsSet("PDFBOARD_EXPORT_AUDIT") && renderer.isValid()) {
            auto persistence=UBPersistenceManager::persistenceManager();
            auto doc=persistence->createNewDocument("", "Export audit "+sample["id"].toString(), false);
            const auto uuid=QUuid::createUuid();const auto objects=doc->persistencePath()+"/"+UBPersistenceManager::objectDirectory;
            QDir().mkpath(objects);const auto source=objects+"/"+uuid.toString()+".pdf";
            QFile::copy(sample["copy"].toString(),source);
            auto pdf=PDFRenderer::rendererForUuid(uuid,source,true);pdf->attach();
            int index=0;UBImportPDF importer;
            for(const auto no:sample["pages"].toArray()) {
                auto scene=persistence->createDocumentSceneAt(doc,index,false);
                auto item=new UBGraphicsPDFItem(pdf,no.toInt());importer.placeImportedItemToScene(scene,item);
                QPainterPath mark;mark.moveTo(-100,-100);mark.lineTo(100,-100);scene->addClassroomPath(mark,QPen(Qt::blue,3));
                persistence->persistDocumentScene(doc,scene,index,false,true);++index;
            }
            pdf->detach();persistence->waitForPendingSaves();
            QTimer dismiss;int warnings=0;QObject::connect(&dismiss,&QTimer::timeout,[&]{if(auto box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())){++warnings;box->accept();}});dismiss.start(50);
            UBExportFullPDF exporter;sample["exported"]=exporter.persistsDocument(doc,output+"/"+sample["id"].toString()+"-export.pdf");
            sample["rasterFallback"]=exporter.usedRasterFallback();sample["error"]=exporter.lastMergeError();sample["normalized"]=exporter.normalizedSourceCount();sample["warnings"]=warnings;
            results.append(sample);QFile report(output+"/export-results.json");report.open(QIODevice::WriteOnly);report.write(QJsonDocument(results).toJson());continue;
        }
        if(renderer.isValid()) for(const auto number:sample["pages"].toArray()) {
            const int page=number.toInt();const auto natural=renderer.pageSizeF(page);
            const auto size=natural.scaled(QSizeF(1600,1600),Qt::KeepAspectRatio).toSize();
            QImage raster(size,QImage::Format_RGB32);raster.fill(Qt::white);QPainter painter(&raster);
            painter.scale(size.width()/natural.width(),size.height()/natural.height());
            renderer.render(&painter,page,false);painter.end();
            const auto path=output+"/"+sample["id"].toString()+"-p"+QString::number(page)+"-app.png";
            pages.append(QJsonObject{{"page",page},{"saved",raster.save(path)},{"width",size.width()},{"height",size.height()}});
        }
        sample["renders"]=pages;results.append(sample);
        QFile report(output+"/app-results.json");report.open(QIODevice::WriteOnly);report.write(QJsonDocument(results).toJson());
    }
    // Use the same controller shutdown as classroom tests. Jumping straight out
    // of the event loop leaves live scene/controller resources during cleanup.
    if (QCoreApplication::arguments().contains("--shutdown-after-tests")) {
        QTimer::singleShot(100,[]{if(auto box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
            if(box->objectName()=="closeSaveConfirmation")box->button(QMessageBox::Discard)->click();});
        UBApplication::mainWindow->close();
    } else QApplication::exit(0);
    return true;
}
