// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QDialog>
#include <QEventLoop>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QOperatingSystemVersion>
#include <QScreen>
#include <QSysInfo>
#include <QTimer>
#include <QtMath>

static void settleDialogGeometry()
{
    QEventLoop loop;
    QTimer::singleShot(80, &loop, &QEventLoop::quit);
    loop.exec();
}

// Compare with a plain native dialog, not only the requested Qt size. On the
// 14393/15063 native window manager a repeated resize can subtract 6 physical
// pixels from the client width (4 logical at 150%, 6 at 100%). Bound that
// observed allowance using the actual DPR, record
// the control evidence, and still test every product control's reachability.
static bool boundedNativeDialogSize(const QSize& actual, const QSize& requested, qreal dpr)
{
    if (!qIsFinite(dpr) || dpr < 1.0 || dpr > 4.0)
        return false;
    const auto os = QOperatingSystemVersion::current();
    const bool observedOldWindows = os.type() == QOperatingSystemVersion::Windows
        && os.majorVersion() == 10 && (os.microVersion() == 14393 || os.microVersion() == 15063);
    const int maximumWidthDifference = observedOldWindows ? qCeil(6.0 / dpr) : 0;
    return actual.height() == requested.height()
        && actual.width() <= requested.width()
        && actual.width() >= requested.width() - maximumWidthDifference;
}

static bool matchesNativeDialogSizes(const QSize& actual, const QSize& requested,
                                    const QList<QSize>& native, const QList<QSize>& requests, qreal dpr)
{
    if (requests.isEmpty() || native.size() != 2 * requests.size()
        || !boundedNativeDialogSize(actual, requested, dpr))
        return false;
    bool observedDifference = false;
    for (int i = 0; i < native.size(); ++i) {
        const auto referenceRequest = requests[i % requests.size()];
        if (!boundedNativeDialogSize(native[i], referenceRequest, dpr))
            return false;
        observedDifference |= referenceRequest.width() - native[i].width()
            == requested.width() - actual.width();
    }
    return observedDifference;
}

static QList<QSize> nativeDialogSizes(QWidget* parent, const QList<QSize>& requests,
                                    QSize initial, bool fixed, const QString& reportPath)
{
    QDialog reference(parent);
    reference.setWindowTitle(QStringLiteral("Native dialog geometry control"));
    reference.resize(initial);
    reference.show();
    settleDialogGeometry();
    QList<QSize> sizes;
    QJsonArray rows;
    // Repeat on the same window: the native resize response can alternate.
    for (int pass = 0; pass < 2; ++pass) for (const auto& requested : requests) {
        if (fixed) reference.setFixedSize(requested);
        else reference.resize(requested);
        settleDialogGeometry();
        sizes.append(reference.size());
        rows.append(QJsonObject{{"pass", pass}, {"requestedWidth", requested.width()}, {"requestedHeight", requested.height()},
            {"actualWidth", reference.width()}, {"actualHeight", reference.height()},
            {"frameWidth", reference.frameGeometry().width()}, {"frameHeight", reference.frameGeometry().height()}});
    }
    QFile report(reportPath);
    const auto evidence=QJsonDocument(QJsonObject{
        {"kernel", QSysInfo::kernelVersion()}, {"qt", qVersion()},
        {"platformOptions", QString::fromLatin1(qgetenv("QT_QPA_PLATFORM"))},
        {"devicePixelRatio", reference.devicePixelRatioF()}, {"rows", rows}}).toJson();
    if (!report.open(QIODevice::WriteOnly) || report.write(evidence)!=evidence.size()) return {};
    reference.close();
    return sizes;
}
