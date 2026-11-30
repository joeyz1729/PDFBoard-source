/*
 * Copyright (C) 2015-2022 Département de l'Instruction Publique (DIP-SEM)
 *
 * Copyright (C) 2013 Open Education Foundation
 *
 * Copyright (C) 2010-2013 Groupement d'Intérêt Public pour
 * l'Education Numérique en Afrique (GIP ENA)
 *
 * This file is part of OpenBoard.
 *
 * OpenBoard is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License,
 * with a specific linking exception for the OpenSSL project's
 * "OpenSSL" library (or with modified versions of it that use the
 * same license as the "OpenSSL" library).
 *
 * OpenBoard is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenBoard. If not, see <http://www.gnu.org/licenses/>.
 */




#ifndef UBITEM_H
#define UBITEM_H

#include <QtGui>
#include <functional>
#include "core/UB.h"
#include "domain/UBGraphicsItemDelegate.h"

class UBGraphicsScene;
class UBGraphicsItem;
class UBItemCloneContext;

class UBItem
{
    protected:

        UBItem();

    public:
        virtual ~UBItem();

        enum RenderingQuality
        {
            RenderingQualityNormal = 0, RenderingQualityHigh
        };

        enum CacheBehavior
        {
            CacheNotAllowed,
            CacheAllowed,
            nbrCacheBehavior
        };

        virtual QUuid uuid() const
        {
                return mUuid;
        }

        virtual void setUuid(const QUuid& pUuid)
        {
                mUuid = pUuid;
        }

        virtual RenderingQuality renderingQuality() const
        {
            return mRenderingQuality;
        }

        virtual void setRenderingQuality(RenderingQuality pRenderingQuality)
        {
            mRenderingQuality = pRenderingQuality;
        }

        virtual void setCacheBehavior(CacheBehavior cacheBehavior)
        {
            mCacheBehavior = cacheBehavior;
        }

        CacheBehavior cacheBehavior() const { return mCacheBehavior; }

        virtual UBItem* deepCopy() const = 0;
        virtual UBItem* deepCopy(UBItemCloneContext&) const { return deepCopy(); }

        virtual void copyItemParameters(UBItem *copy) const = 0;

        virtual std::shared_ptr<UBGraphicsScene> scene() // TODO UB 4.x should be pure virtual ...
        {
            return 0;
        }

        virtual QUrl sourceUrl() const
        {
            return mSourceUrl;
        }

        virtual void setSourceUrl(const QUrl& pSourceUrl)
        {
            mSourceUrl = pSourceUrl;
        }

    protected:

        QUuid mUuid;

        RenderingQuality mRenderingQuality;

        QUrl mSourceUrl;

        CacheBehavior mCacheBehavior;
};

class UBGraphicsItem
{
protected:
    UBGraphicsItem() : mDelegate(NULL)
    {
        // NOOP
    }
    virtual ~UBGraphicsItem();
    void setDelegate(UBGraphicsItemDelegate* mDelegate);

public:
    virtual int type() const = 0;

    UBGraphicsItemDelegate *Delegate() const;

    static void assignZValue(QGraphicsItem*, qreal value);
    static bool isRotatable(QGraphicsItem *item);
    static bool isFlippable(QGraphicsItem *item);
    static bool isLocked(QGraphicsItem *item);
    static bool isHiddenOnDisplay(QGraphicsItem *item);
    static QUuid getOwnUuid(QGraphicsItem *item);

    static UBGraphicsItemDelegate *Delegate(QGraphicsItem *pItem);

    void remove(bool canUndo = true);

    virtual void clearSource(){}

private:
    UBGraphicsItemDelegate* mDelegate;
};

// Per-operation object correspondence. Generic deepCopy keeps its historical
// identities; only the classroom caller rekeys the finished detached tree.
class UBItemCloneContext
{
public:
    enum class Stage { Object, ResourceRead, ResourceWrite, PartialWrite, SceneAdded };
    QGraphicsItem* clone(const QGraphicsItem* original);
    const QList<QPair<const QGraphicsItem*, QGraphicsItem*>>& pairs() const { return mPairs; }
    bool fail(Stage stage) {
        const int index = ++mCalls[int(stage)];
        return mFault && mFault(stage, index);
    }
private:
    friend class UBCopyHardeningTestAccess;
    std::function<bool(Stage, int)> mFault; // Set only by the separate test executable.
    int mCalls[5] = {};
    QHash<const QGraphicsItem*, QGraphicsItem*> mCopies;
    QList<QPair<const QGraphicsItem*, QGraphicsItem*>> mPairs;
};

#endif // UBITEM_H
