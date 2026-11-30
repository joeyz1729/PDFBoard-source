// SPDX-License-Identifier: GPL-3.0-only
#include "domain/UBPaperStyle.h"
#include "frameworks/UBFileSystemUtils.h"
#include <QRegularExpression>
#include <QButtonGroup>
#include <QScreen>
#include <QScrollArea>
static void runPaperStyleIntegration(const std::function<void(const char*,bool)>& check,const QString& directory)
{
    auto board=UBApplication::boardController;
    auto doc=UBPersistenceManager::persistenceManager()->createNewDocument();
    board->setActiveDocumentScene(doc);
    // Construct an unstyled legacy blank explicitly; new documents can inherit user paper preferences.
    board->activeScene()->setBackground(false,plain);
    board->activeScene()->classroomPaperTone=-1;
    check("legacy sheet keeps unstyled background",board->activeScene()->classroomPaperTone==-1);
    // Exercise actual scene rendering and legacy SVG loading, not only the paper helper.
    auto legacy = board->activeScene();
    for (auto pattern : {ruled, crossed}) {
        legacy->classroomPaperTone = -1;
        legacy->setBackground(false, pattern);
        check("legacy patterned sheet upgrades to warm ivory", legacy->classroomPaperTone == 1);
        auto renderPaper = [&] {
            QImage image(842,595,QImage::Format_ARGB32_Premultiplied); image.fill(Qt::transparent);
            QPainter painter(&image);
            legacy->render(&painter,QRectF(0,0,842,595),legacy->classroomPageRect(),Qt::IgnoreAspectRatio);
            painter.end(); return image;
        };
        const auto expected = renderPaper();
        check("legacy paper has warm empty margins", expected.pixelColor(10,10)==UBPaperStyle::color(1));
        for (qreal zoom : {.25,.6,1.,3.}) {
            legacy->setBackgroundZoomFactor(zoom);
            legacy->setBackgroundGridSize(37);
            for (auto context : {UBGraphicsScene::Screen,UBGraphicsScene::NonScreen,UBGraphicsScene::PdfExport}) {
                legacy->setRenderingContext(context);
                check("legacy grid settings zoom and export cannot restore old paper",renderPaper()==expected);
            }
        }
        legacy->setRenderingContext(UBGraphicsScene::Screen);
        legacy->setModified(true);
        board->persistCurrentScene(true); UBPersistenceManager::persistenceManager()->waitForPendingSaves();
        const QString fileName=doc->persistencePath()+UBFileSystemUtils::digitFileFormat("/page%1.svg",board->activeSceneIndex());
        QFile file(fileName);
        check("legacy paper fixture opens",file.open(QIODevice::ReadOnly));
        QString svg=QString::fromUtf8(file.readAll());file.close();
        const QRegularExpression toneAttribute("\\s+(?:[\\w-]+:)?paper-tone=\"[^\"]*\"");
        check("legacy fixture strips saved paper tone",svg.contains(toneAttribute));
        svg.remove(toneAttribute);
        check("legacy paper fixture writes",file.open(QIODevice::WriteOnly|QIODevice::Truncate));
        file.write(svg.toUtf8());file.close();
        auto loaded=UBSvgSubsetAdaptor::loadScene(doc,board->activeSceneIndex());
        check("old SVG without tone migrates its pattern",loaded && loaded->classroomPaperTone==1 && loaded->pageBackground()==pattern);
        check("copy of old SVG retains modern paper",loaded && loaded->sceneDeepCopy()->classroomPaperTone==1);
        expected.save(directory+QString("/migrated-paper-%1.png").arg(int(pattern)));
    }
    legacy->setBackground(false,plain);legacy->classroomPaperTone=-1;
    legacy->setModified(true);
    legacy->setBackgroundZoomFactor(1.);
    for(int tone=0;tone<3;++tone) for(int pattern=0;pattern<3;++pattern) {
        const bool landscape=pattern!=1;
        board->insertBlankPage(false,landscape?QSize(842,595):QSize(595,842),
            pattern==1?ruled:pattern==2?crossed:plain,
            landscape?QSizeF(841.8898,595.2756):QSizeF(595.2756,841.8898),tone);
        auto page=board->activeScene();
        board->persistCurrentScene(true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();
        auto loaded=UBSvgSubsetAdaptor::loadScene(doc,board->activeSceneIndex());
        check("paper tone and pattern survive session reload",loaded && loaded->classroomPaperTone==tone && loaded->pageBackground()==page->pageBackground());
        auto copied=page->sceneDeepCopy();
        check("paper tone and physical size survive page copy",copied->classroomPaperTone==tone && copied->classroomPaperPoints==page->classroomPaperPoints);
        QImage paper(842,842,QImage::Format_ARGB32_Premultiplied);paper.fill(Qt::transparent);QPainter p(&paper);
        UBPaperStyle::paint(&p,QRectF(0,0,landscape?842:595,landscape?595:842),pattern,tone);p.end();
        check("paper margin uses selected opaque color",paper.pixelColor(10,10)==UBPaperStyle::color(tone));
        if(pattern==2) {
            const qreal mm=842./297.,x=15*mm,y=22*mm;
            check("grid has grouped lines and quiet writing cells",paper.pixelColor(qRound(x+2*mm),qRound(y+2*mm))==UBPaperStyle::color(tone) && paper.pixelColor(qRound(x),qRound(y+2*mm))!=UBPaperStyle::color(tone));
        }
    }
    UBExportFullPDF exporter;
    const QString path=directory+"/warm-paper-templates.pdf";
    check("all paper styles export as PDF",exporter.persistsDocument(doc,path));
    XPDFRenderer renderer(path,false);
    check("paper PDF has all original and inserted sheets",renderer.isValid() && renderer.pageCount()==10);
    if(renderer.isValid()) for(int i=1;i<=9;++i) {
        const QSizeF size=renderer.pageSizeF(i+1);
        QImage img(qRound(size.width()),qRound(size.height()),QImage::Format_ARGB32_Premultiplied);img.fill(Qt::white);
        QPainter p(&img);renderer.render(&p,i+1,false);p.end();
        const auto actual=img.pixelColor(10,10),expected=UBPaperStyle::color((i-1)/3);
        check("exported PDF retains warm paper color",qAbs(actual.red()-expected.red())<=2 && qAbs(actual.green()-expected.green())<=2 && qAbs(actual.blue()-expected.blue())<=2);
        // The existing PDF writer rounds MediaBox coordinates to whole points.
        const QSizeF points=renderer.pointSizeF(i+1);
        check("exported paper retains A4 physical dimensions",qAbs(qMin(points.width(),points.height())-595.2756)<.5 && qAbs(qMax(points.width(),points.height())-841.8898)<.5);
        img.save(directory+QString("/warm-paper-%1.png").arg(i));
    }
    auto ui=dynamic_cast<UBPDFBoardInterface*>(UBApplication::mainWindow->findChild<QObject*>("pdfBoardInterface"));
    auto window=UBApplication::mainWindow;const QSize originalSize=window->size();
    for(const QSize size : {QSize(1280,768),QSize(800,600),QSize(640,480),QSize(480,320)}) {
        window->resize(size);QApplication::processEvents();
        const auto transform=board->controlView()->transform();const auto pageCount=doc->pageCount();
        QTimer::singleShot(100,[&]{
            auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());
            check("paper button panel opens",dialog!=nullptr);if(!dialog)return;
            auto tone=dialog->findChild<QButtonGroup*>("paperTone");auto pattern=dialog->findChild<QButtonGroup*>("paperPattern");auto orientation=dialog->findChild<QButtonGroup*>("paperOrientation");
            check("paper panel has direct choices without dropdowns or preview",tone && tone->buttons().size()==3 && orientation && orientation->buttons().size()==2 && dialog->findChildren<QComboBox*>().isEmpty() && !dialog->findChild<QLabel*>("paperPreview"));
            const QRect bounds=QRect(window->mapToGlobal(QPoint()),window->size()).intersected(window->screen()->availableGeometry());
            check("paper panel fits window and available screen",bounds.contains(dialog->frameGeometry()));
            check("paper panel remains compact",dialog->width()<=380 && dialog->height()<=354);
            auto insert=dialog->findChild<QPushButton*>("paperInsert");
            check("add button stays visible on short windows",insert && insert->height()>=44 && dialog->rect().contains(QRect(insert->mapTo(dialog,QPoint()),insert->size())));
            if(tone && pattern) {tone->button(2)->click();pattern->button(2)->click();}
            check("direct choices retain exclusive selection",tone && tone->checkedId()==2 && pattern && pattern->checkedId()==2);
            bool touchTargets=true;for(auto group:dialog->findChildren<QButtonGroup*>())for(auto button:group->buttons())touchTargets &= button->height()>=44;
            check("paper choices keep touch target height",touchTargets);
            dialog->grab().save(directory+QString("/paper-buttons-%1x%2.png").arg(size.width()).arg(size.height()));
            dialog->findChild<QPushButton*>("paperClose")->click();
        });
        ui->showInsertPageDialog();
        check("closing paper panel changes neither pages nor zoom",doc->pageCount()==pageCount && board->controlView()->transform()==transform);
    }
    window->resize(originalSize);QApplication::processEvents();
    UBApplication::mainWindow->grab().save(directory+"/warm-pixel-classroom.png");
}
