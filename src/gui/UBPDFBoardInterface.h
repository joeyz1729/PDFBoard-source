// SPDX-License-Identifier: GPL-3.0-only
#ifndef UBPDFBOARDINTERFACE_H
#define UBPDFBOARDINTERFACE_H

#include <QObject>
#include <QString>
#include <QList>
#include <QColor>
#include <QMap>

class UBMainWindow;
class QWidget;
class QToolBar;
class QMenu;
class QLabel;
class QSettings;
class QAction;
class QDoubleSpinBox;
class QComboBox;
class QGridLayout;

// Classroom interface; the existing board, persistence and PDF engines remain shared.
class UBPDFBoardInterface : public QObject
{
public:
    explicit UBPDFBoardInterface(UBMainWindow* window);
    static bool enabled();
    bool confirmClose();
    void createBlankPage(bool before, bool landscape, int background, int paperTone = 1);
    QImage captureLasso(bool annotations);
    void showInsertPageDialog();
    enum class CaptureDestination { CurrentPage, NewPage };
    void captureSelection(CaptureDestination destination);

protected:
    bool eventFilter(QObject* object, QEvent* event) override;

private:
    void showSettings();
    void finishRectCapture(bool accepted);
    int mCapturePreviousTool = 0;
    void applyClassroomSettings();
    void openFile(const QString& path = QString());
    bool exportPdf(bool saveAs = false);
    bool mConfirmingClose = false;
    QList<QAction*> mSelectionColors;
    QMap<QString,QString> mPdfTargets, mPdfSources;
    QAction* mKeepAspect = nullptr;
    void updateSelectionOptions();
    bool writeDocument(const QString& path, bool pdf);
    void refreshRecent();
    void rememberFile(const QString& path);
    void updatePage();
    void positionToolbar(int area);
    void updateDockLayout();
    void positionToolOptions();
    void positionPageControls();
    void dismissThumbnails();
    QList<QWidget*> mSidePagers;
    QList<QLabel*> mPageLabels;
    void refreshToolOptionsVisibility();
    void observeSelection();
    QString documentKey() const;
    void hideLegacyUi();
    void updateToolOptions();
    void loadInkPreset();
    void saveInkPreset();
    QString inkPresetKey() const;
    QList<QAction*> mPresetActions;
    QList<QAction*> mColorActions;
    QMenu* mPresetEditor;
    QDoubleSpinBox* mInkWidth;
    QComboBox* mInkStyle;
    QComboBox* mShape;
    QAction* mShapeAction;
    QAction* mColorAction;
    QColor mInkColor;
    bool mLoadingPreset = false;

    UBMainWindow* mWindow;
    QToolBar* mToolbar;
    QToolBar* mDock;
    QGridLayout* mDockRow = nullptr;
    QMenu* mOverflowMenu = nullptr;
    QAction* mOverflowAction = nullptr;
    QList<QAction*> mPageActions;
    bool mUpdatingDock = false;
    bool mCompactOptions = false;
    QToolBar* mFileToolbar;
    QToolBar* mPageToolbar;
    QToolBar* mOptions;
    QAction* mPinOptions = nullptr;
    QAction* mCaptureCancel = nullptr;
    bool mOptionsOpen = true;
    bool mCanvasInputActive = false;
    int mOptionsGroup = -1;
    QMetaObject::Connection mSelectionConnection;
    QLabel* mToolLabel;
    QList<QAction*> mInkOptions;
    QList<QAction*> mEraserOptions;
    QList<QAction*> mSelectionOptions;
    QAction* mPagesAction = nullptr;
    QAction* mClearPageAction = nullptr;
    QAction* mPalmEraserAction = nullptr;
    QMenu* mRecent;
    QLabel* mPageLabel;
    QSettings* mSettings;
    bool mBusy = false;
};

#endif
