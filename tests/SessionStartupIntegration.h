#pragma once

// This entrypoint and automatic dialog control exist only in PDFBoardTests.
struct UBSessionDirectoryTestAccess
{
    static void fail(int stage) { UBSettings::sSessionDirectoryFailure = stage; }
};

static QString startupProbeMode, startupProbeRoot, startupSessionPath;
static bool startupProbeObserved = false;
static QJsonObject startupProbeReport;

static void observeStartupProbe()
{
    if (startupProbeMode == "normal") {
        startupProbeObserved = UBApplication::mainWindow && UBApplication::boardController;
        if (!startupProbeObserved) return;
        startupSessionPath = UBSettings::userDocumentDirectory();
        QString error;
        startupProbeReport["reusesSession"] = UBSettings::prepareDocumentDirectory(&error)
            && UBSettings::userDocumentDirectory() == startupSessionPath;
        startupProbeReport["writable"] = QFileInfo(startupSessionPath).isDir();
        UBApplication::mainWindow->grab().save(startupProbeRoot+"/normal-startup.png");
        QTimer::singleShot(100, [] {
            if (auto dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                if(dialog->objectName()=="closeSaveConfirmation") dialog->button(QMessageBox::Discard)->click();
        });
        UBApplication::mainWindow->close();
    } else if (auto dialog=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
        if(dialog->objectName()!="sessionDirectoryFailure") return;
        startupProbeObserved = !UBApplication::mainWindow && !UBApplication::boardController;
        startupProbeReport["noClassroomCreated"] = startupProbeObserved;
        startupProbeReport["message"] = dialog->text();
        startupProbeReport["chineseMessage"] = dialog->text().contains(QStringLiteral("无法创建软件工作目录"));
        // Visible startup dialogs activate the application before a board exists.
        // Drive the same event even when the test launcher hides its first window.
        QEvent activation(QEvent::ApplicationActivate);
        QApplication::sendEvent(qApp, &activation);
        QKeyEvent shiftDown(QEvent::KeyPress, Qt::Key_Shift, Qt::ShiftModifier);
        QKeyEvent shiftUp(QEvent::KeyRelease, Qt::Key_Shift, Qt::NoModifier);
        QApplication::sendEvent(qApp, &shiftDown);
        QApplication::sendEvent(qApp, &shiftUp);
        startupProbeReport["fileMessageDelivered"] = QMetaObject::invokeMethod(qApp, "receivedMessage", Qt::DirectConnection,
            Q_ARG(quint32, 2), Q_ARG(QByteArray, QByteArray("startup-probe.pdf")));
        startupProbeReport["preClassroomEventsSafe"] = true;
        dialog->grab().save(startupProbeRoot+"/startup-error.png");
        dialog->accept();
    }
}

static void scheduleStartupProbe()
{
    auto timer = new QTimer(qApp);
    QObject::connect(timer, &QTimer::timeout, timer, [timer] {
        observeStartupProbe();
        if(startupProbeObserved) timer->stop();
    });
    timer->start(500);
    QTimer::singleShot(15000, [] { if (!startupProbeObserved) QCoreApplication::exit(12); });
}
