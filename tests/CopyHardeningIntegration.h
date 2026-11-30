// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "domain/UBGraphicsGroupContainerItem.h"
#include "domain/UBGraphicsPixmapItem.h"
#include "domain/UBGraphicsSvgItem.h"
#include "domain/UBGraphicsTextItem.h"
#include "domain/UBGraphicsMediaItem.h"
#include "domain/UBGraphicsWidgetItem.h"
#include <qpa/qwindowsysteminterface.h>
#include <stdexcept>
#include <QScopeGuard>

class UBCopyHardeningTestAccess
{
public:
    static bool duplicate(UBItemCloneContext& context, QString& error) { return UBApplication::boardController->duplicateSelection(context, error); }
    static void fault(UBItemCloneContext& context, UBItemCloneContext::Stage stage, int at, bool throws = false) {
        context.mFault = [=](UBItemCloneContext::Stage current, int count) {
            if (current != stage || count != at) return false;
            if (throws) throw std::runtime_error("injected clone failure");
            return true;
        };
    }
    static int objectCalls(const UBItemCloneContext& context) { return context.mCalls[0]; }
};

// No HTML is loaded: this fixture tests classification, not WebEngine behavior.
class UnsupportedCopyWidgetFixture : public UBGraphicsWidgetItem
{
public:
    UBItem* deepCopy() const override { throw std::runtime_error("unsupported widget was cloned"); }
    void copyItemParameters(UBItem*) const override {}
};

template<class Check>
static void runCopyHardeningIntegration(Check check, const QString& directory)
{
    auto board = UBApplication::boardController;
    auto document=UBPersistenceManager::persistenceManager()->createNewDocument();
    board->setActiveDocumentScene(document);
    auto scene = board->activeScene();
    // Construct the resource prescribed by the documented legacy-format XML.
    QPixmap legacyPixels(40,30);legacyPixels.fill(Qt::blue);
    const QDir legacyImages(QDir(document->persistencePath()).filePath("images"));
    QDir().mkpath(legacyImages.path());
    legacyPixels.save(legacyImages.filePath("{11111111-1111-4111-8111-111111111111}.png"));
    QFile fixture(":/copy-fixtures/legacy-single-child.svg");
    check("legacy single-child fixture is available",fixture.open(QIODevice::ReadOnly));
    auto legacy=UBSvgSubsetAdaptor::loadScene(document,fixture.readAll());
    const QUuid legacyId("{22222222-2222-4222-8222-222222222222}");
    auto legacyGroup=legacy ? dynamic_cast<UBGraphicsGroupContainerItem*>(legacy->itemForUuid(legacyId)) : nullptr;
    check("legacy single-child group loads intact",legacyGroup && legacyGroup->childItems().size()==1);
    if(legacyGroup && legacyGroup->childItems().size()==1) {
        auto child=dynamic_cast<UBGraphicsPixmapItem*>(legacyGroup->childItems().first());
        check("legacy child pixels and position load unchanged",child && child->pixmap().toImage()==legacyPixels.toImage() &&
            QLineF(child->mapToScene(QPointF()),QPointF(20,30)).length()<.001);
        legacy->removeItem(legacyGroup);legacy->removeItemFromDeletion(legacyGroup);
        scene->addItem(legacyGroup);legacyGroup->setPos(legacyGroup->pos()+QPointF(15,25));
        scene->deselectAllItems();legacyGroup->setSelected(true);
        board->duplicateSelection();
        auto selectedLegacy=scene->selectedItems();
        auto duplicate=selectedLegacy.size()==1 ? dynamic_cast<UBGraphicsGroupContainerItem*>(selectedLegacy.first()) : nullptr;
        check("legacy group copies as a single-child editable group",duplicate && duplicate!=legacyGroup && duplicate->childItems().size()==1);
        if(duplicate) {
            board->persistCurrentScene(true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();
            auto reopened=UBSvgSubsetAdaptor::loadScene(document,board->activeSceneIndex());
            bool intact=bool(reopened), unique=true;QSet<QUuid> seen;
            if(reopened)for(auto item:reopened->items())if(auto model=dynamic_cast<UBItem*>(item)){
                unique &= !seen.contains(model->uuid());seen.insert(model->uuid());
            }
            for(auto expected:{legacyGroup,duplicate}) {
                auto found=reopened ? dynamic_cast<UBGraphicsGroupContainerItem*>(reopened->itemForUuid(expected->uuid())) : nullptr;
                intact &= found && found->childItems().size()==1;
                if(found && found->childItems().size()==1) {
                    auto actual=dynamic_cast<UBGraphicsPixmapItem*>(found->childItems().first());
                    auto source=expected->childItems().first();
                    intact &= actual && actual->pixmap().toImage()==legacyPixels.toImage();
                    if(actual)for(const auto point:{QPointF(),QPointF(40,30)})
                        intact &= QLineF(actual->mapToScene(point),source->mapToScene(point)).length()<.001;
                }
            }
            check("legacy moved and copied groups survive save reload with identical geometry and pixels",intact);
            check("legacy copy reload has unique content identities",unique);
        }
    }
    scene->deselectAllItems();
    auto text=scene->addText("alpha beta",QPointF());
    text->activateTextEditor(true);
    auto view=board->controlView();
    UBApplication::mainWindow->showNormal(); UBApplication::mainWindow->raise();
    UBApplication::mainWindow->activateWindow();
    QApplication::setActiveWindow(UBApplication::mainWindow); view->setFocus();
    scene->setFocusItem(text,Qt::OtherFocusReason);
    auto cursor=text->textCursor();cursor.setPosition(0);cursor.setPosition(5,QTextCursor::KeepAnchor);text->setTextCursor(cursor);
    auto key=[&](int code) {
        auto window=UBApplication::mainWindow->windowHandle();
        QWindowSystemInterface::handleKeyEvent<QWindowSystemInterface::SynchronousDelivery>(window,QEvent::KeyPress,code,Qt::ControlModifier);
        QWindowSystemInterface::handleKeyEvent<QWindowSystemInterface::SynchronousDelivery>(window,QEvent::KeyRelease,code,Qt::ControlModifier);
        QApplication::processEvents();
    };
    const int textUndo=UBApplication::undoStack->index();
    key(Qt::Key_C);
    check("native Ctrl+C copies canvas text without duplicating frame",QApplication::clipboard()->text()=="alpha" && UBApplication::undoStack->index()==textUndo);
    key(Qt::Key_X);check("native Ctrl+X cuts selected canvas text",text->toPlainText()==" beta");
    key(Qt::Key_V);check("native Ctrl+V pastes canvas text",text->toPlainText()=="alpha beta");
    text->activateTextEditor(false);scene->clearFocus();

    scene->deselectAllItems();
    QPixmap pixels(40, 30); pixels.fill(Qt::blue);
    auto original = scene->addPixmap(pixels, nullptr, QPointF(), 1, false);
    original->setSelected(true);
    board->duplicateSelection();
    auto selected = scene->selectedItems();
    check("copy allocates a fresh layer level", selected.size() == 1 &&
          selected.first()->data(UBGraphicsItemData::ItemOwnZValue) != original->data(UBGraphicsItemData::ItemOwnZValue));
    scene->deselectAllItems();
    auto outer = new UBGraphicsGroupContainerItem;
    auto inner = new UBGraphicsGroupContainerItem;
    auto leaf = new UBGraphicsPixmapItem; leaf->setPixmap(pixels);
    scene->addItem(outer);scene->addItem(inner);scene->addItem(leaf);
    inner->addToGroup(leaf); outer->addToGroup(inner);
    outer->setSelected(true);
    board->duplicateSelection();
    bool unique = true;
    QSet<QUuid> ids;
    for (auto item : scene->items()) if (auto model = dynamic_cast<UBItem*>(item)) {
        if (model->uuid().isNull()) continue;
        unique &= !ids.contains(model->uuid()); ids.insert(model->uuid());
    }
    check("nested copy has no duplicate content UUIDs", unique);
    scene->deselectAllItems();
    auto extra = new UBGraphicsPixmapItem; extra->setPixmap(pixels); scene->addItem(extra); inner->addToGroup(extra);
    auto third=new UBGraphicsPixmapItem;third->setPixmap(pixels);scene->addItem(third);inner->addToGroup(third);
    QPainterPath strokePath; strokePath.moveTo(0,0); strokePath.lineTo(35,25);
    auto ink = scene->addClassroomPath(strokePath,QPen(Qt::red,3));
    ink->setPos(20,30); ink->setTransform(QTransform().rotate(25).scale(1.3,.7));
    const auto oldTransform = ink->transform(); const auto oldPos = ink->pos();
    const QDir images(QDir(board->selectedDocument()->persistencePath()).filePath("images"));
    auto files = [&] {
        QMap<QString,QByteArray> result;
        for (const auto& name : images.entryList(QDir::Files | QDir::Hidden)) {
            QFile file(images.filePath(name)); file.open(QIODevice::ReadOnly);
            result.insert(name,QCryptographicHash::hash(file.readAll(),QCryptographicHash::Sha256));
        }
        return result;
    };
    for (bool nestedWidget : {false,true}) {
        scene->deselectAllItems();
        auto unsupported = nestedWidget
            ? static_cast<QGraphicsItem*>(new UnsupportedCopyWidgetFixture)
            : static_cast<QGraphicsItem*>(new UBGraphicsAudioItem(QUrl()));
        QGraphicsItem* root = unsupported;
        if (nestedWidget) {
            auto group = new UBGraphicsGroupContainerItem;
            group->addToGroup(unsupported); root = group;
        }
        scene->addItem(root);root->setFlag(QGraphicsItem::ItemIsSelectable,true);
        original->setSelected(true);root->setSelected(true);
        const auto beforeItems=scene->items(), beforeSelection=scene->selectedItems();
        const auto beforeFiles=files();
        const int beforeIndex=UBApplication::undoStack->index(), beforeCount=UBApplication::undoStack->count();
        UBItemCloneContext context;QString rejection;
        check("unsupported selection explains the rejected type before cloning",
            !UBCopyHardeningTestAccess::duplicate(context,rejection) &&
            rejection.contains(nestedWidget ? QStringLiteral("控件") : QStringLiteral("媒体")) &&
            UBCopyHardeningTestAccess::objectCalls(context)==0);
        check("unsupported selection leaves items resources selection and undo unchanged",
            scene->items()==beforeItems && scene->selectedItems()==beforeSelection && files()==beforeFiles &&
            UBApplication::undoStack->index()==beforeIndex && UBApplication::undoStack->count()==beforeCount);
        scene->removeItem(root);scene->removeItemFromDeletion(root);delete root;
        check("unsupported media or widget fixture destruction completes",true);
    }
    auto select = [&] { scene->deselectAllItems(); outer->setSelected(true); ink->setSelected(true); };
    select();
    using Stage = UBItemCloneContext::Stage;
    QList<QGraphicsItem*> remaining{outer,ink};
    int objectCount=0;
    while(!remaining.isEmpty()) {
        auto item=remaining.takeLast();
        if(!dynamic_cast<UBItem*>(item))continue;
        ++objectCount;remaining.append(item->childItems());
    }
    for (Stage stage : {Stage::Object,Stage::ResourceRead,Stage::ResourceWrite,Stage::PartialWrite}) {
        for (int at : {1,2,stage==Stage::Object ? objectCount : 3}) {
            const auto beforeFiles=files(); const auto beforeItems=scene->items();
            const auto beforeSelection=scene->selectedItems();
            const int index=UBApplication::undoStack->index(), count=UBApplication::undoStack->count();
            UBItemCloneContext context; UBCopyHardeningTestAccess::fault(context,stage,at);
            QString error;
            check("injected failure aborts complete copy",!UBCopyHardeningTestAccess::duplicate(context,error) && !error.isEmpty());
            check("failed copy retains scene selection and undo history",scene->items()==beforeItems && scene->selectedItems()==beforeSelection && UBApplication::undoStack->index()==index && UBApplication::undoStack->count()==count);
            check("failed copy leaves no resource residue",files()==beforeFiles);
            check("failed copy preserves original ink transform",ink->transform()==oldTransform && ink->pos()==oldPos);
        }
    }
    // Fail after the second root is in the scene, with a pre-existing redo
    // branch. Cleanup must not destroy that branch or its command pointers.
    board->duplicateSelection(); UBApplication::undoStack->undo(); select();
    const int redoIndex=UBApplication::undoStack->index(), redoCount=UBApplication::undoStack->count();
    const auto redoCommand=UBApplication::undoStack->command(redoIndex);
    for (bool throws : {false,true}) {
        const auto beforeItems=scene->items(), beforeSelection=scene->selectedItems();
        const auto beforeFiles=files();const bool modified=scene->isModified();
        UBItemCloneContext context;QString failure;
        UBCopyHardeningTestAccess::fault(context,Stage::SceneAdded,2,throws);
        check("failure after second scene insertion aborts copy",!UBCopyHardeningTestAccess::duplicate(context,failure));
        check("scene insertion rollback restores objects resources selection and modified state",
            scene->items()==beforeItems && scene->selectedItems()==beforeSelection && files()==beforeFiles && scene->isModified()==modified);
        check("scene insertion rollback preserves existing redo command",
            UBApplication::undoStack->index()==redoIndex && UBApplication::undoStack->count()==redoCount &&
            UBApplication::undoStack->command(redoIndex)==redoCommand);
    }
    UBApplication::undoStack->redo();
    check("pre-existing redo remains usable after scene insertion rollback",UBApplication::undoStack->index()==redoIndex+1);
    select();
    // Force a child failure while deepCopy has temporarily reset the original.
    for (bool throws : {false,true}) {
        UBItemCloneContext context; UBCopyHardeningTestAccess::fault(context,Stage::Object,2,throws);
        QGraphicsItem* cloned=nullptr;
        try { cloned=context.clone(ink); } catch (const std::runtime_error&) {}
        check("child failure restores original stroke group",!cloned && ink->transform()==oldTransform && ink->pos()==oldPos);
        delete cloned;
    }
    // Duplicate old UUIDs must not collapse the object correspondence map.
    const auto extraId=extra->uuid(); extra->setUuid(leaf->uuid());
    leaf->setRotation(17);leaf->setScale(.8);leaf->setOpacity(.6);
    inner->setRotation(-11);outer->setTransform(QTransform().scale(1.2,.9));
    select(); UBItemCloneContext collisionContext; QString error;
    check("copy supports distinct originals with colliding old UUIDs",UBCopyHardeningTestAccess::duplicate(collisionContext,error));
    QSet<QUuid> newIds; bool fresh=true;
    bool geometryPreserved=true;
    const QPointF copyOffset=board->controlView()->mapToScene(QPoint(12,12))-board->controlView()->mapToScene(QPoint());
    for (const auto& pair:collisionContext.pairs()) {
        const auto id=dynamic_cast<UBItem*>(pair.second)->uuid();
        fresh &= !newIds.contains(id) && id!=dynamic_cast<const UBItem*>(pair.first)->uuid();newIds.insert(id);
        for(const QPointF point:{QPointF(),QPointF(3,7)})
            geometryPreserved &= QLineF(pair.first->mapToScene(point)+copyOffset,pair.second->mapToScene(point)).length()<.001;
        geometryPreserved &= qAbs(pair.first->effectiveOpacity()-pair.second->effectiveOpacity())<.001;
    }
    check("identity rewrite affects only detached copies",fresh && extra->uuid()==leaf->uuid());
    extra->setUuid(extraId);
    check("successful copy leaves original transform intact",ink->transform()==oldTransform && ink->pos()==oldPos);
    check("nested copy retains transforms and effective opacity",geometryPreserved);
    const auto copiedResources=files();
    UBApplication::undoStack->undo();
    check("undo preserves resources needed for redo",files()==copiedResources);
    UBApplication::undoStack->redo();
    check("redo restores copied selection objects",scene->items().contains(collisionContext.pairs().last().second));

    // Persist the copied tree after removing the originals; copied resources
    // and identities must stand on their own, including nested descendants.
    const bool inkInScene=ink->scene()==scene.get();
    scene->removeItem(outer);if(inkInScene)scene->removeItem(ink);
    const auto putBack=qScopeGuard([&]{scene->addItem(outer);if(inkInScene)scene->addItem(ink);});
    board->persistCurrentScene(true);UBPersistenceManager::persistenceManager()->waitForPendingSaves();
    QFile::copy(QDir(document->persistencePath()).filePath("page000.svg"),directory+"/nested-source.svg");
    auto loaded=UBSvgSubsetAdaptor::loadScene(document,board->activeSceneIndex());
    bool reloaded=bool(loaded);
    QJsonArray reloadDetails;
    for(const auto& pair:collisionContext.pairs()) {
        if(pair.second->type()==UBGraphicsPolygonItem::Type)continue; // SVG rebuilds stroke polygons.
        const auto id=dynamic_cast<UBItem*>(pair.second)->uuid();
        auto found=loaded ? loaded->itemForUuid(id) : nullptr;
        // Generic persistence snapshots historically give top-level stroke
        // groups fresh identities. Preserve that contract; compare geometry.
        if(!found && pair.second->type()==UBGraphicsStrokesGroup::Type && loaded)
            for(auto item:loaded->items())if(item->type()==UBGraphicsStrokesGroup::Type &&
                item->data(UBGraphicsItemData::ItemOwnZValue)==pair.second->data(UBGraphicsItemData::ItemOwnZValue) &&
                QLineF(item->sceneBoundingRect().center(),pair.second->sceneBoundingRect().center()).length()<.05)
                found=item;
        reloadDetails.append(QJsonObject{{"uuid",id.toString()},{"type",pair.second->type()},{"found",found!=nullptr},
            {"expectedZ",pair.second->data(UBGraphicsItemData::ItemOwnZValue).toDouble()},
            {"actualZ",found ? found->data(UBGraphicsItemData::ItemOwnZValue).toDouble():0.}});
        reloaded &= found && found->data(UBGraphicsItemData::ItemOwnZValue)==pair.second->data(UBGraphicsItemData::ItemOwnZValue);
        if(found && pair.second->type()==UBGraphicsGroupContainerItem::Type)
            reloaded &= found->childItems().size()==pair.second->childItems().size();
        if(auto picture=dynamic_cast<UBGraphicsPixmapItem*>(found)) {
            reloaded &= picture->pixmap().toImage()==pixels.toImage();
            reloaded &= qAbs(picture->effectiveOpacity()-pair.second->effectiveOpacity())<.001;
            for(const QPointF point:{QPointF(),QPointF(10,20)})
                reloaded &= QLineF(picture->mapToScene(point),pair.second->mapToScene(point)).length()<.05;
        }
    }
    check("nested copy survives source removal persistence and reload",reloaded);
    QFile reloadReport(directory+"/nested-reload.json");reloadReport.open(QIODevice::WriteOnly);reloadReport.write(QJsonDocument(reloadDetails).toJson());reloadReport.close();

    scene->deselectAllItems();
    const QByteArray svgBytes("<svg xmlns='http://www.w3.org/2000/svg' width='30' height='20'><rect width='30' height='20' fill='red'/></svg>");
    auto svg=new UBGraphicsSvgItem(svgBytes);scene->addItem(svg);svg->setFlag(QGraphicsItem::ItemIsSelectable,true);svg->setSelected(true);
    UBItemCloneContext svgContext;
    check("missing SVG file uses complete in-memory vector bytes",UBCopyHardeningTestAccess::duplicate(svgContext,error));
    auto svgCopy=scene->selectedItems().isEmpty() ? nullptr : dynamic_cast<UBGraphicsSvgItem*>(scene->selectedItems().first());
    check("SVG copy selects its result",svgCopy!=nullptr);
    if(!svgCopy)return;
    QFile svgResource(images.filePath(svgCopy->uuid().toString()+".svg"));svgResource.open(QIODevice::ReadOnly);
    check("SVG fallback is not rasterized",svgResource.readAll()==svgBytes);svgResource.close();
    scene->deselectAllItems();
    auto invalid=new UBGraphicsPixmapItem;scene->addItem(invalid);invalid->setFlag(QGraphicsItem::ItemIsSelectable,true);invalid->setSelected(true);
    UBItemCloneContext missing;
    check("missing image without pixels aborts with source error",!UBCopyHardeningTestAccess::duplicate(missing,error) && error.contains(QStringLiteral("读取")));
    scene->removeItem(invalid);scene->removeItemFromDeletion(invalid);delete invalid;

    // Compare source-file reuse against encoding, without a machine-dependent pass threshold.
    QJsonArray timings;
    for (const QSize size : {QSize(3000,4000),QSize(4096,4096)}) {
        QImage large(size,QImage::Format_RGB32);
        for(int y=0;y<large.height();++y) {
            auto row=reinterpret_cast<QRgb*>(large.scanLine(y));
            for(int x=0;x<large.width();++x)row[x]=qRgb((x*17+y)%256,(x+y*7)%256,(x*3+y*13)%256);
        }
        auto picture=new UBGraphicsPixmapItem;picture->setPixmap(QPixmap::fromImage(large));scene->addItem(picture);picture->setFlag(QGraphicsItem::ItemIsSelectable,true);
        for(int repeat=0;repeat<4;++repeat) {
            scene->deselectAllItems();picture->setSelected(true);
            UBItemCloneContext context;QElapsedTimer timer;timer.start();
            const bool ok=UBCopyHardeningTestAccess::duplicate(context,error);const auto elapsed=timer.elapsed();
            check("large image copy succeeds",ok);
            timings.append(QJsonObject{{"width",size.width()},{"height",size.height()},{"mode",repeat?"file-copy":"encode"},{"milliseconds",elapsed}});
            if(ok)picture=dynamic_cast<UBGraphicsPixmapItem*>(scene->selectedItems().first());
        }
    }
    QFile timingFile(directory+"/copy-performance.json");timingFile.open(QIODevice::WriteOnly);timingFile.write(QJsonDocument(timings).toJson());
    scene->deselectAllItems();
}
