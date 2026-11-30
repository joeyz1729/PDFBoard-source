// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QObject>
#include <QFutureWatcher>
#include <atomic>
#include <memory>
#include "UpdateCore.h"
class QWidget;class QSettings;class QAction;class QLabel;class QPushButton;class QDialog;
class PDFBoardUpdateDialog;
class UBUpdateController:public QObject {
 Q_OBJECT
public:
 explicit UBUpdateController(QWidget* window,QSettings* settings);
 void showDialog();void check(bool manual=false);void download();void installRequested();
 bool prepareClose();bool wantsInstall()const{return mInstallRequested;}
 static bool recoverStartup();
signals:void statusChanged(const QString& text);
private:
 friend struct UpdateDialogTestAccess;
 struct Result{QString error,stage;PDFUpdate::Manifest manifest; qint64 bytes=0;bool ready=false,cancelled=false;};
 void start(bool download,bool manual);void display(const QString& status);void refresh();
 QWidget* mWindow;QSettings* mSettings;QAction* mAction=nullptr;PDFBoardUpdateDialog* mDialog=nullptr;QPushButton* mCheck=nullptr;QPushButton* mDownload=nullptr;QPushButton* mInstall=nullptr;QPushButton* mCancel=nullptr;
 QFutureWatcher<Result>* mWatcher=nullptr;std::shared_ptr<std::atomic_bool> mStop;Result mResult;QString mText;bool mManual=false,mInstallRequested=false,mBusy=false;
};
