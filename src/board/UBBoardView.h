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



#ifndef UBBOARDVIEW_H_
#define UBBOARDVIEW_H_

#define CONTROLVIEW_OBJ_NAME "ControlView"

#include <QtGui>
#include <QGraphicsView>
#include <QRubberBand>
#include <memory>

#include "core/UB.h"
#include "board/UBInkMaterial.h"
#include "domain/UBGraphicsDelegateFrame.h"

class UBBoardController;
class UBDocumentProxy;
class UBGraphicsScene;
class UBGraphicsWidgetItem;
class UBRubberBand;
class UBSnapIndicator;

class UBBoardView : public QGraphicsView
{
    Q_OBJECT

public:

    UBBoardView(UBBoardController* pController, QWidget* pParent = 0, bool isControl = false, bool isDesktop = false);
    UBBoardView(UBBoardController* pController, int pStartLayer, int pEndLayer, QWidget* pParent = 0, bool isControl = false, bool isDesktop = false);
    virtual ~UBBoardView();

    std::shared_ptr<UBGraphicsScene> scene();

    void forcedTabletRelease();

    void setToolCursor(int tool);

    void rubberItems();
    void moveRubberedItems(QPointF movingVector);

    void setMultiselection(bool enable);
    bool isMultipleSelectionEnabled() { return mMultipleSelectionIsEnabled; }

    void setBoxing(const QMargins& margins);
    QPolygonF selectionFramePolygon();
    QRectF classroomCaptureRect();
    bool classroomGestureActive() const { return mRectCaptureActive || mTouchState != TouchIdle || mPagePan || mClassroomActive || mMouseButtonIsPressed || mTabletStylusIsPressed || mLassoActive || !mLassoMovingItems.isEmpty(); }
    qreal classroomLaserOpacity() const;
    bool classroomHoldRecognized() const { return mHoldRecognized; }
    QString touchDiagnostic() const;
    static constexpr int PalmThresholdMin = 1, PalmThresholdMax = 100, PalmThresholdDefault = 20;
    void configurePalmEraser(bool enabled,qreal threshold);
    void configureClassroomTiming(int laserMs,int holdMs);
    int classroomLaserCount() const { return mLaserTrails.size() + (mClassroomActive && mClassroomTool == UBStylusTool::Pointer ? 1 : 0); }
    void updateSnapIndicator(Qt::Corner corner, QPointF snapPoint, double angle = 0);

    // work around for handling tablet events on MAC OS with Qt 4.8.0 and above
#if defined(Q_OS_OSX)
    bool directTabletEvent(QEvent *event);
    QWidget *widgetForTabletEvent(QWidget *w, const QPoint &pos);
#endif
signals:
    void classroomCaptureFinished(bool accepted);
    void resized(QResizeEvent* event);
    void shown();
    void mouseReleased();
    void painted(const QRectF region);

protected:

    bool itemIsLocked(QGraphicsItem *item);
    bool isUBItem(QGraphicsItem *item); // we should to determine items who is not UB and use general scene behavior for them.
    bool isCppTool(QGraphicsItem *item);
    void handleItemsSelection(QGraphicsItem *item);
    bool itemShouldReceiveMousePressEvent(QGraphicsItem *item);
    bool itemShouldReceiveSuspendedMousePressEvent(QGraphicsItem *item);
    bool itemHaveParentWithType(QGraphicsItem *item, int type);
    bool itemShouldBeMoved(QGraphicsItem *item);
    QGraphicsItem* determineItemToPress(QGraphicsItem *item);
    QGraphicsItem* determineItemToMove(QGraphicsItem *item);
    void handleItemMousePress(QMouseEvent *event);
    void handleItemMouseMove(QMouseEvent *event);

    virtual bool event (QEvent * e);
    bool viewportEvent(QEvent* event) override;

    virtual void keyPressEvent(QKeyEvent *event);
    virtual void tabletEvent(QTabletEvent * event);
    virtual void mouseDoubleClickEvent(QMouseEvent *event);
    virtual void mousePressEvent(QMouseEvent *event);
    virtual void mouseMoveEvent(QMouseEvent *event);
    virtual void mouseReleaseEvent(QMouseEvent *event);
    virtual void wheelEvent(QWheelEvent *event);
    virtual void leaveEvent ( QEvent * event);

    virtual void focusOutEvent ( QFocusEvent * event );

    virtual void drawItems(QPainter *painter, int numItems,
                           QGraphicsItem *items[],
                           const QStyleOptionGraphicsItem options[]);

    virtual void dropEvent(QDropEvent *event);
    virtual void dragMoveEvent(QDragMoveEvent *event);

    virtual void resizeEvent(QResizeEvent * event);

    virtual void paintEvent(QPaintEvent *event);

    virtual void drawBackground(QPainter *painter, const QRectF &rect);
    virtual void drawForeground(QPainter *painter, const QRectF &rect);

    virtual void scrollContentsBy(int dx, int dy);

private:

    void init();
    void cancelLassoGesture();
    bool handleClassroomTouch(QTouchEvent* event);
    void dispatchTouchMouse(QEvent::Type type, const QPointF& point);
    void cancelTouchOperation();
    void finishTouch();
    bool ignoreTouchMouse(const QMouseEvent* event) const;
    enum TouchState { TouchIdle, TouchSingle, TouchNavigation, TouchConsumed };
    TouchState mTouchState = TouchIdle;
    bool mDispatchingTouch = false;
    int mTouchSingleId = -1;
    int mTouchTool = -1;
    int mTouchPairA = -1, mTouchPairB = -1;
    QPointF mTouchLastPoint, mTouchCenter;
    qreal mTouchDistance = 0;
    enum NavigationMode { NavigationPending, NavigationPan, NavigationZoom };
    NavigationMode mNavigationMode = NavigationPending;
    QPointF mTouchStartCenter;
    qreal mTouchStartDistance = 0;
    bool mPalmEnabled = false, mPalmActive = false;
    qreal mPalmThreshold = PalmThresholdDefault, mMaxContactMinor = 0;
    qreal mGesturePalmThreshold = PalmThresholdDefault;
    bool mGesturePalmEnabled = false;
    int mLaserDuration = 2000, mActiveLaserDuration = 2000, mHoldDelay = 500;
    int mPalmId = -1, mPalmSavedTool = -1, mPalmSavedEraser = 1;
    void restorePalmTool();
    QElapsedTimer mTouchEnded;
    int mTouchEvents = 0, mTouchMaxContacts = 0, mTouchNavigations = 0;
    QString mTouchDeviceName;
    int mTouchDeviceMaximum = 0;
    std::weak_ptr<UBGraphicsScene> mTouchScene;

    inline bool shouldDisplayItem(QGraphicsItem *item)
    {
        bool ok;
        int itemLayerType = item->data(UBGraphicsItemData::ItemLayerType).toInt(&ok);
        return (ok && (itemLayerType >= mStartLayer && itemLayerType <= mEndLayer));
    }

    QList<QUrl> processMimeData(const QMimeData* pMimeData);

    UBBoardController* mController;

    int mStartLayer, mEndLayer;
    bool mFilterZIndex;

    bool mTabletStylusIsPressed;
    bool mUsingTabletEraser;

    bool mPendingStylusReleaseEvent;

    bool mMouseButtonIsPressed;
    QPointF mPreviousPoint;
    QPoint mMouseDownPos;

    bool mPenPressureSensitive;
    bool mMarkerPressureSensitive;
    bool mUseHighResTabletEvent;

    QRubberBand *mRubberBand;
    bool mIsCreatingTextZone;
    bool mIsCreatingSceneGrabZone;

    bool isAbsurdPoint(QPoint point);

    bool mVirtualKeyboardActive;
    bool mOkOnWidget;

    bool mWidgetMoved;
    QPointF mFirstPressedMousePos;
    QPointF mLastPressedMousePos;
    QList<QPointF> mCornerPoints;

    /* when an item is moved around, the tracking must stop if the object is deleted */
    QGraphicsItem *_movingItem;

    QGraphicsItem *getMovingItem() {
        return _movingItem;
    }

    void setMovingItem(QGraphicsItem *item) {
        // if the current moving item is a qobject, it MUST be disconnected
        if (_movingItem) {
            QObject *moving_item_obj = dynamic_cast<QObject*>(_movingItem);
            if (moving_item_obj != nullptr)
                disconnect(moving_item_obj, &QObject::destroyed, this, &UBBoardView::movingItemDestroyed);
        }

        // attach the new moving item if relevant
        if (item) {
            QObject *item_obj = dynamic_cast<QObject*>(item);
            if (item_obj != nullptr)
                connect(item_obj, &QObject::destroyed, this, &UBBoardView::movingItemDestroyed);
        }
        _movingItem = item;
    }

    QMouseEvent *suspendedMousePressEvent;

    bool moveRubberBand;
    UBRubberBand *mUBRubberBand;

    QList<QGraphicsItem *> mRubberedItems;
    QSet<QGraphicsItem*> mJustSelectedItems;

    int mLongPressInterval;
    QTimer mLongPressTimer;

    bool mIsDragInProgress;
    bool mMultipleSelectionIsEnabled;
    bool bIsControl;
    bool bIsDesktop;
    bool mRubberBandInPlayMode;

    QMargins mMargins{};
    UBSnapIndicator* mSnapIndicator{nullptr};
    QGraphicsItem* singleEditableShape(QPainterPath& path, QPen& pen);
    void cancelShapeEdit();
    void updateShapeEdit(const QPointF& point);
    void finishShapeEdit();
    QGraphicsItem* mShapeEditItem = nullptr;
    std::weak_ptr<UBGraphicsScene> mShapeEditScene;
    QPainterPath mShapeEditOriginal, mShapeEditPreview;
    QPen mShapeEditPen;
    qreal mShapeEditOpacity = 1;
    int mShapeEditHandle = -1;
    QPointF mShapeEditPress;
    void beginHoldShape(const QPointF& point);
    bool trackHoldShape(const QPointF& point);
    void cancelHoldShape();
    void commitHoldShape();
    QTimer mHoldShapeTimer;
    QVector<QPointF> mHoldPoints;
    QPointF mHoldAnchor;
    QPainterPath mHoldShapePath, mHoldBasePath;
    QTransform mHoldFrame;
    QPointF mHoldDragOrigin;
    bool mHoldClosed = false;
    QPen mHoldPen;
    std::weak_ptr<UBGraphicsScene> mHoldScene;
    QSet<QGraphicsItem*> mHoldExisting;
    bool mHoldRecognized = false;
    void updateClassroomPath(const QPointF& point);
    bool mClassroomActive = false;
    int mClassroomTool = -1;
    int mClassroomShape = 0;
    bool mFountainActive = false;
    UBInkMaterial::FountainOptions mFountainOptions;
    qreal mInputPressure = 0.8;
    QList<QPair<QPointF,qreal>> mFountainSamples;
    QPainterPath mClassroomPath;
    QPen mClassroomPen;
    QPointF mClassroomOrigin;
    QElapsedTimer mLaserClock;
    qint64 mLaserReleasedAt = 0;
    bool mOutsidePress = false;
    bool mPagePan = false;
    QPoint mPagePanLast;
    QList<QPair<QPainterPath, QRectF>> mLaserTrails;
    std::weak_ptr<UBDocumentProxy> mLaserDocument;
    QPointF mLaserPageOffset;
    QTimer mLaserTimer;
    bool mRectCaptureActive = false, mCaptureIsRectangle = false;
    QPointF mRectCaptureOrigin;
    QRectF mCaptureRect;
    std::weak_ptr<UBGraphicsScene> mCaptureScene;
    bool mLassoActive = false;
    QPainterPath mLassoPath;
    QList<QGraphicsItem*> mLassoMovingItems;
    QList<QPointF> mLassoStartPositions;
    QList<QTransform> mLassoStartTransforms;
    int mLassoTransformMode = 0; // move, uniform scale, rotate
    qreal mLassoStartFrameAngle = 0;
    QPointF mLassoTransformAnchor;
    QPointF mLassoMoveOrigin;
    std::weak_ptr<UBGraphicsScene> mLassoScene;
    QList<QGraphicsItem*> mSelectionFrameItems;
    QPolygonF mSelectionLocalFrame;
    std::weak_ptr<UBGraphicsScene> mSelectionFrameScene;

    static bool hasSelectedParents(QGraphicsItem * item);

private slots:
    void settingChanged(QVariant newValue);
    void movingItemDestroyed(QObject* item = nullptr);

public slots:
    void virtualKeyboardActivated(bool b);
    void longPressEvent();

};

#endif /* UBBOARDVIEW_H_ */
