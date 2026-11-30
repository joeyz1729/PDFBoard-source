// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QUndoCommand>
#include "UBGraphicsScene.h"
#include "UBGraphicsPolygonItem.h"
#include "UBEditableShape.h"
class UBAnnotationColorCommand : public QUndoCommand {
    struct Ink { UBGraphicsPolygonItem* item; QColor color,light,dark; };
    struct Shape { QGraphicsItem* item; QByteArray before,after; };
    std::shared_ptr<UBGraphicsScene> mScene;
    QList<Ink> mInk; QList<Shape> mShapes; QColor mColor;
    QColor tinted(QColor previous) const {auto c=mColor;c.setAlpha(previous.alpha());return c;}
    void collect(QGraphicsItem* item) {
        if(item==mScene->backgroundObject())return;
        if(auto ink=dynamic_cast<UBGraphicsPolygonItem*>(item)) mInk.append({ink,ink->color(),ink->colorOnLightBackground(),ink->colorOnDarkBackground()});
        QPainterPath path;QPen pen;
        if(UBEditableShape::read(item,path,pen)) {
            const auto before=item->data(UBEditableShape::DataKey).toByteArray();pen.setColor(tinted(pen.color()));
            UBEditableShape::store(item,path,pen);const auto after=item->data(UBEditableShape::DataKey).toByteArray();
            item->setData(UBEditableShape::DataKey,before);mShapes.append({item,before,after});
        }
        for(auto child:item->childItems())collect(child);
    }
    void apply(bool forward) {
        for(const auto& ink:mInk){ink.item->setColor(forward?tinted(ink.color):ink.color);ink.item->setColorOnLightBackground(forward?tinted(ink.light):ink.light);ink.item->setColorOnDarkBackground(forward?tinted(ink.dark):ink.dark);}
        for(const auto& shape:mShapes)shape.item->setData(UBEditableShape::DataKey,forward?shape.after:shape.before);
        mScene->setModified(true);mScene->update();
    }
public:
    UBAnnotationColorCommand(std::shared_ptr<UBGraphicsScene> scene,QColor color):mScene(scene),mColor(color) {
        setText(QStringLiteral("更改批注颜色"));
        const auto selected=scene->selectedItems();
        for(auto item:selected){bool child=false;for(auto p=item->parentItem();p;p=p->parentItem())if(selected.contains(p)){child=true;break;}if(!child)collect(item);}
    }
    bool empty() const{return mInk.isEmpty();}
    void undo() override{apply(false);} void redo() override{apply(true);}
};
